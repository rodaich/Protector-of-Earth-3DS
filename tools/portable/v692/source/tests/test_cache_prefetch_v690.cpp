#include "psp_cache_prefetch_v690.hpp"
#include <cassert>
#include <thread>
#include <atomic>
#include <vector>
struct MockWorker{
 std::thread th;
 std::atomic<bool> done_{true},hold_{false};
 bool submit(void(*f)(void*)noexcept,void* p){
  if(!done())return false;
  if(th.joinable())th.join();
  done_=false;th=std::thread([=,this]{while(hold_.load())std::this_thread::yield();f(p);done_.store(true);});return true;
 }
 bool done(){return done_.load();}
 void wait(){if(th.joinable())th.join();}
} mock;
int main(){
 using namespace ben10::atrac_detail::v690;
 enabled=true;
 auto*f=std::tmpfile();assert(f);
 std::vector<unsigned char> bytes(32*1024);for(unsigned i=0;i<bytes.size();++i)bytes[i]=(i*7+i/73)&255;
 assert(std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size());std::rewind(f);
 PendingT<MockWorker,mock> p;
 std::array<unsigned char,8581> out{};
 assert(p.submit(f,0,0,8580,false));assert(p.take(0,8580,out.data())==1);assert(!std::memcmp(out.data(),bytes.data(),8580));
 assert(p.submit(f,1,8580,8580,false));assert(p.take(1,8580,out.data())==1);assert(!std::memcmp(out.data(),bytes.data()+8580,8580));
 assert(p.submit(f,2,17160,8581,true));assert(p.take(9,8581,out.data())==-1);
 assert(p.submit(f,3,30000,8580,true));assert(p.take(3,8580,out.data())==-1);
 assert(p.submit(f,4,123,8581,true));int tag=-1;assert(p.take(4,8581,out.data(),&tag)==1);assert(tag==bytes[123+388]&&!std::memcmp(out.data(),bytes.data()+123,388)&&!std::memcmp(out.data()+388,bytes.data()+123+389,8192));
 assert(p.submit(f,5,123,389,true));p.discard();assert(!p.queued());
 assert(p.take(4,389,out.data())==0);
 assert(stats.submitted==6&&stats.failed==1&&stats.unused==2);
 // Completed first reader remains consumable while second reader is pending.
 auto*g=std::tmpfile();assert(g);assert(std::fwrite(bytes.data(),1,bytes.size(),g)==bytes.size());std::rewind(g);
 PendingT<MockWorker,mock> second;
 assert(p.submit(f,6,0,8580,true));mock.wait();
 mock.hold_=true;assert(second.submit(g,0,0,8580,false));
 assert(p.take(6,8580,out.data())==1&&!mock.done());
 mock.hold_=false;assert(second.take(0,8580,out.data())==1);
 std::fclose(g);std::fclose(f);
}
