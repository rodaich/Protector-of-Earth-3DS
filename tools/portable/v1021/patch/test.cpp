#include "psp_cia_heap_v1021.hpp"
#include <cassert>
#include <cstdio>
using namespace psp::v1021;
int main(){
 unsigned cases=0;
 for(U b=12u*MiB;b<=178u*MiB;b+=4096u) {
  U old=std::min(24u*MiB,b/6u);
  auto q=plan(b,72u*MiB,old,true),h=plan(b,72u*MiB,old,false);
  assert(h.app_cap==72u*MiB&&h.linear==old);
  assert(q.linear<=old&&q.linear<=b&&q.linear%4096u==0&&q.app_cap<=96u*MiB);
  assert(std::min(q.app_cap,b-q.linear)>=std::min(72u*MiB,b-old));
  ++cases;
 }
 assert(select_available(40*MiB,90*MiB,true,85*MiB,true,true)==85*MiB);
 assert(select_available(40*MiB,0,false,82*MiB,true,true)==82*MiB);
 assert(select_available(40*MiB,0,false,82*MiB,true,false)==40*MiB);
 assert(select_available(40*MiB,90*MiB,true,85*MiB,true,false)==90*MiB);
 auto q=plan(90050560u,72u*MiB,20u*MiB,true);
 std::printf("PASS %u budgets; prior measured CIA budget=%u app_before=%u app_after=%u linear_after=%u\n",cases,90050560u,69079040u,std::min(q.app_cap,90050560u-q.linear),q.linear);
}
