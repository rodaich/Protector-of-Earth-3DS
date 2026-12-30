#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
namespace psp::v1204 {
using U=std::uint32_t;using Q=std::uint64_t;
struct Row{U pc{},target{},calls{};};
inline std::array<Row,2048> rows{};
inline Q total{},accepted{},refused{},returns{};
inline U hash(U x,U y){x^=y*0x9e3779b9u;x^=x>>16u;x*=0x7feb352du;x^=x>>15u;return x;}
inline __attribute__((always_inline)) void target(bool active,U pc,U dest){
 if(!active)return;++total;
 auto i=hash(pc,dest)&(rows.size()-1u);
 for(unsigned p=0;p<32u;++p,i=(i+1u)&(rows.size()-1u)){
  auto&r=rows[i];if(!r.calls){r={pc,dest,1u};++accepted;return;}
  if(r.pc==pc&&r.target==dest){if(r.calls==UINT32_MAX){++refused;return;}++r.calls;++accepted;return;}
 }
 ++refused;
}
inline __attribute__((always_inline)) void returned(bool active){if(active)++returns;}
inline void write(FILE*f){
 std::fprintf(f,"PSP_VM_CALL_TARGET_V1204\nQ %llu %llu %llu %llu\n",(unsigned long long)total,(unsigned long long)accepted,(unsigned long long)refused,(unsigned long long)returns);
 for(auto&r:rows)if(r.calls)std::fprintf(f,"K %08x %08x %u\n",r.pc,r.target,r.calls);
}
}
