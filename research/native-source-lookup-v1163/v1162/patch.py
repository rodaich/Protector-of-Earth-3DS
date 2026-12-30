#!/usr/bin/env python3
"""V1162: pass exact owner proof directly into immutable snapshot range.
No mutable source read after publish. A previous audited proof is not trusted
if any subsequent audit revokes it in the current selection.
"""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
def one(s,x,y):
 assert s.count(x)==1,x
 return s.replace(x,y,1)
rel='runtime/ben10/psp_ge_read_snapshot_v113.hpp'
s=(a.source/rel).read_text()
t=(a.source/'third_party/P3P3DS/recomp/PSPRecomp/include/psprecomp/psp_ge_read_snapshot_v113.hpp').read_text()
assert s==t
s=one(s,'        const auto offset=lo-r.offset,n=hi-lo;const auto*src=raw944_', '''        // Flag 2 is set exclusively by the owner while all guest writers
        // are paused, before partition publication. It is never a guess.
        // On proof revocation, selection clears every flag before publication.
        if(std::atomic_ref<std::uint32_t>(r.failed944).load(std::memory_order_relaxed)&2u)return true;
        const auto offset=lo-r.offset,n=hi-lo;const auto*src=raw944_''')
s=one(s,'    struct FinalAtlas944{','''    template<class Resolve,class Revoked> void select_parallel_atlas1162(bool use,const void*source,Raw944 raw,Resolve&&resolve,Revoked&&revoked)noexcept{
        if(!parallel_prepared_||sealed_||!source||!raw)return;
        use_atlas943_=use;parallel_atlas944_=true;atlas_source944_=source;raw944_=raw;
        bool any=false;
        for(auto&r:ranges_){const auto q=resolve(r.begin,std::size_t(r.end-r.begin));r.atlas=q.source;
            const bool proven=use&&q.source&&q.owner_exact;r.failed944=proven?2u:0u;any|=proven;}
        // A late audit failure invalidates every already-selected proof.
        // Previous immutable candidates still go through normal exact compare.
        if(any&&revoked())for(auto&r:ranges_)r.failed944=0;
    }
    struct FinalAtlas944{''')
s=one(s,'if(std::atomic_ref<std::uint32_t>(r.failed944).load(std::memory_order_relaxed)){','if(std::atomic_ref<std::uint32_t>(r.failed944).load(std::memory_order_relaxed)&1u){')
rel2='runtime/ben10/psp_source_external_v1140.hpp';t=(a.source/rel2).read_text()
t=one(t,'inline psp::v1159::RangeProof<psp::v946::LocalWatch> rangeproof1159;','inline psp::v1159::RangeProof<psp::v946::LocalWatch> rangeproof1159;\ninline bool direct_owner1162=false;')
t=one(t,'  auto&ctx=psp::v1159::context<M>;ctx.begin(m);','''  if(direct_owner1162){
   p.select_parallel_atlas1162(mode==2u,&m,[](const void*o,std::uint32_t a,std::size_t n)->const std::uint8_t*{return static_cast<const M*>(o)->raw_pointer(a,n);},
    [&](auto a,auto n){++parallel.ranges;auto*q=candidate1145(a,n);auto result=rangeproof1159.select(m,m.v946_watch(),psp::v1142::atlas,a,n,q);
     if(result.source)++parallel.candidates;return result;},[&]{return rangeproof1159.revoked();});
   return true;
  }
  auto&ctx=psp::v1159::context<M>;ctx.begin(m);''')
rel3='platform/3ds-ben10/main.cpp';m=(a.source/rel3).read_text()
m=one(m,"const int c=std::fgetc(wf);std::fclose(wf);psp::v1140::rangeproof1159.mode=c=='A'?1u:c=='P'?2u:0u;",'''const int c=std::fgetc(wf);std::fclose(wf);psp::v1140::rangeproof1159.mode=c=='A'?1u:c=='P'?2u:0u;
                            if(auto*pf=std::fopen(PSP_REPORT_ROOT "/v1162-direct-owner.flag","rb")){std::fclose(pf);psp::v1140::direct_owner1162=true;}''')
for rel,body in [(rel,s),('third_party/P3P3DS/recomp/PSPRecomp/include/psprecomp/psp_ge_read_snapshot_v113.hpp',s),(rel2,t),(rel3,m)]:
 out=a.output/rel;out.parent.mkdir(parents=True,exist_ok=True);out.write_text(body)
print('V1162 direct range proof overlay staged (not applied), both snapshot header copies byte identical')
