#pragma once
// Bounded read-ahead over immutable resource files. The worker owns its own
// FILE*, never guest memory or the GPU. Foreground never waits for an I/O job.
#include <array>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <limits>
#ifdef __3DS__
#include <3ds.h>
#else
#include <thread>
#include <chrono>
#endif
namespace psp::v39 {
class ReadAhead {
public:
    static constexpr std::size_t block=64u<<10;
    struct File {std::string path;std::uint64_t size{};};
    struct Stats {std::uint64_t hits{},bytes{},requests{},completed{},failed{},busy{};int actual_core{-1};bool active{};};
private:
    struct Slot {std::shared_ptr<const File> file;std::uint64_t at{},age{};std::size_t n{};std::array<std::uint8_t,block> data{};};
    struct Task {std::shared_ptr<const File> file;std::uint64_t at{};};
    std::array<Slot,4> slots_{};
    std::mutex lock_;
    Task pending_{},inflight_{};
    std::array<std::uint8_t,block> scratch_{};
    std::atomic<bool> stopping_{false},active_{false};
    std::atomic<int> actual_{-1};
    std::uint64_t age_{};
    Stats stats_{};
#ifdef __3DS__
    Thread thread_{};
#else
    std::thread thread_{};
#endif
    static bool matches(const Slot& s,const std::shared_ptr<const File>& f,std::uint64_t at){return s.file==f&&s.at==at&&s.n;}
    static void entry(void* p){static_cast<ReadAhead*>(p)->loop();}
    void loop(){
#ifdef __3DS__
        actual_.store(svcGetProcessorID());
#endif
        while(!stopping_.load()){
            Task t;
            {
                std::lock_guard<std::mutex> guard(lock_);
                if(pending_.file){t=std::move(pending_);pending_={};inflight_=t;}
            }
            if(!t.file){
#ifdef __3DS__
                svcSleepThread(1000000LL);
#else
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
#endif
                continue;
            }
            // No lock while touching the SD card. An incomplete read is never cached.
            std::size_t got=0;
            const auto n=static_cast<std::size_t>(std::min<std::uint64_t>(block,t.file->size-t.at));
            if(auto* f=std::fopen(t.file->path.c_str(),"rb")){
                if(t.at<=static_cast<std::uint64_t>(std::numeric_limits<long>::max())&&!std::fseek(f,static_cast<long>(t.at),SEEK_SET))
                    got=std::fread(scratch_.data(),1,n,f);
                std::fclose(f);
            }
            {
                std::lock_guard<std::mutex> guard(lock_);
                inflight_={};
                if(got==n&&n){
                    auto& s=*std::min_element(slots_.begin(),slots_.end(),[](const Slot& a,const Slot& b){return a.age<b.age;});
                    s.file=std::move(t.file);s.at=t.at;s.n=n;s.age=++age_;std::memcpy(s.data.data(),scratch_.data(),n);++stats_.completed;
                }else ++stats_.failed;
            }
        }
    }
public:
    ReadAhead()=default;
    ReadAhead(const ReadAhead&)=delete;ReadAhead& operator=(const ReadAhead&)=delete;
    ~ReadAhead(){stop();}
    bool start(){
        if(active_.load())return true;
        stopping_.store(false);
#ifdef __3DS__
        bool is_new=false;if(R_FAILED(APT_CheckNew3DS(&is_new))||!is_new)return false;
        thread_=threadCreate(&ReadAhead::entry,this,32u<<10,0x32,2,false);
        if(!thread_)return false;
#else
        try{thread_=std::thread(&ReadAhead::loop,this);}catch(...){return false;}
#endif
        active_.store(true);return true;
    }
    void stop(){
        if(!active_.exchange(false))return;
        stopping_.store(true);
#ifdef __3DS__
        threadJoin(thread_,U64_MAX);threadFree(thread_);thread_=nullptr;
#else
        thread_.join();
#endif
        // Sources may still hold this object; direct path remains available.
    }
    bool active()const{return active_.load();}
    bool get(const std::shared_ptr<const File>& f,std::uint64_t off,void* dst,std::size_t n){
        if(!active()||!f||!n||n>block||off>=f->size||n>f->size-off)return false;
        const auto base=off/block*block;
        std::lock_guard<std::mutex> guard(lock_);
        for(auto& s:slots_)if(matches(s,f,base)&&off-base+n<=s.n){
            std::memcpy(dst,s.data.data()+static_cast<std::size_t>(off-base),n);s.age=++age_;++stats_.hits;stats_.bytes+=n;return true;
        }
        return false;
    }
    void next(const std::shared_ptr<const File>& f,std::uint64_t end){
        if(!active()||!f||end>=f->size)return;
        auto base=end/block*block;
        std::lock_guard<std::mutex> guard(lock_);
        for(unsigned i=0;i<2;++i){
            bool cached=false;for(const auto& s:slots_)if(matches(s,f,base)){cached=true;break;}
            if(!cached)break;
            base+=block;
            if(base>=f->size)return;
        }
        if(base>=f->size)return;
        if((pending_.file==f&&pending_.at==base)||(inflight_.file==f&&inflight_.at==base))return;
        if(pending_.file){++stats_.busy;return;}
        pending_={f,base};++stats_.requests;
    }
    Stats stats(){
        std::lock_guard<std::mutex> guard(lock_);
        auto s=stats_;s.actual_core=actual_.load();s.active=active();return s;
    }
};
}
