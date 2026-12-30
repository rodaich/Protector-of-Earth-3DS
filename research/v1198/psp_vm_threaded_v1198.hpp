#pragma once
#include <cstdint>
#include <cstdio>
namespace psp::v1198 {
using U=std::uint32_t;using Q=std::uint64_t;
inline unsigned mode{};
inline bool audit_window{};
struct Stats{Q primary{},secondary{},taken_primary{},taken_secondary{},mismatch{},sampled{},digest=1469598103934665603ull;};
inline Stats stats;
inline __attribute__((always_inline)) bool enabled(){return mode>=2u;}
inline __attribute__((always_inline)) void mix(U v){stats.digest^=v;stats.digest*=1099511628211ull;}
template<class C>inline __attribute__((always_inline)) void audit(const C&c,U r4,U r16,U target,U opcode,bool secondary){
 if(!audit_window)return;
 Q n=secondary?++stats.secondary:++stats.primary;
 mix(secondary?1u:0u);mix(target);mix(opcode);mix(r16);
 if((n&31u)==1u){++stats.sampled;for(unsigned i=0;i<32;++i)mix(i==4?r4:i==16?r16:c.gpr[i]);mix(c.pc);mix(c.hi);mix(c.lo);}
}
inline __attribute__((always_inline)) void taken(bool secondary){if(audit_window){if(secondary)++stats.taken_secondary;else ++stats.taken_primary;}}
inline __attribute__((always_inline)) void mismatch(){if(audit_window)++stats.mismatch;}
inline void write(FILE*f){std::fprintf(f,"PSP_VM_THREADED_V1198\nprimary=%llu secondary=%llu taken_primary=%llu taken_secondary=%llu mismatch=%llu sampled=%llu digest=%016llx\n",
 (unsigned long long)stats.primary,(unsigned long long)stats.secondary,(unsigned long long)stats.taken_primary,(unsigned long long)stats.taken_secondary,(unsigned long long)stats.mismatch,(unsigned long long)stats.sampled,(unsigned long long)stats.digest);}
}
