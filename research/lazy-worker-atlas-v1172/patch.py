#!/usr/bin/env python3
"""V1172 frozen immutable atlas, select+compare within existing copy workers.
No owner proof, no live reads after seal, no mutable game data published.
"""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
def one(s,x,y):
 assert s.count(x)==1,x
 return s.replace(x,y,1)
rel='runtime/ben10/psp_ge_read_snapshot_v113.hpp';s=(a.source/rel).read_text()
other='third_party/P3P3DS/recomp/PSPRecomp/include/psprecomp/psp_ge_read_snapshot_v113.hpp'
assert s==(a.source/other).read_text()
s=one(s,'const std::uint8_t* atlas{};mutable std::uint32_t failed944{};','mutable const std::uint8_t* atlas{};mutable std::uint32_t failed944{};')
s=one(s,'    Raw944 raw944_{};', '''    Raw944 raw944_{};
    const void* lazy_source1172_{};
    Raw944 lazy_resolve1172_{};
    // A range can straddle two worker slices. Both calculate the same
    // immutable candidate; only atomic pointer stores overlap.
    static_assert(std::atomic_ref<const std::uint8_t*>::is_always_lock_free);
    const std::uint8_t* lazy_candidate1172(const Range&r)const noexcept{
        const auto*p=lazy_resolve1172_(lazy_source1172_,r.begin,std::size_t(r.end-r.begin));
        if(p)std::atomic_ref<const std::uint8_t*>(r.atlas).store(p,std::memory_order_relaxed);
        return p;
    }
    void match_lazy1172(const Range&r,const std::uint8_t*p,std::size_t lo,std::size_t hi)const noexcept{
        const auto offset=lo-r.offset,n=hi-lo;
        const auto*live=raw944_(atlas_source944_,r.begin+static_cast<std::uint32_t>(offset),n);
        if(!live||(psp::v945::enabled?!psp::v945::equal(live,p+offset,n):std::memcmp(live,p+offset,n)!=0))
            std::atomic_ref<std::uint32_t>(r.failed944).store(1u,std::memory_order_relaxed);
    }
''')
# Clear state on every reset/prepare/finalize; no stale source callback.
old='atlas_source944_=nullptr;raw944_=nullptr;'
assert s.count(old)>=3
s=s.replace(old,old+'lazy_source1172_=nullptr;lazy_resolve1172_=nullptr;')
needle='    struct FinalAtlas944{'
s=one(s,needle,'''    bool select_parallel_atlas_lazy1172(bool use,const void*source,Raw944 raw,const void*view,Raw944 resolve)noexcept{
        if(!parallel_prepared_||sealed_||!use||!source||!raw||!view||!resolve)return false;
        use_atlas943_=true;parallel_atlas944_=true;atlas_source944_=source;raw944_=raw;
        lazy_source1172_=view;lazy_resolve1172_=resolve;return true;
    }
'''+needle)
old='''                    if(parallel_atlas944_&&r.atlas)match_slice944(r,lo,hi);
                    if(!(use_atlas943_&&r.atlas)&&!copy(r.begin+static_cast<std::uint32_t>(lo-r.offset),hi-lo,dst+lo))return false;'''
new='''                    if(lazy_resolve1172_){
                        const auto*p=lazy_candidate1172(r);
                        if(p)match_lazy1172(r,p,lo,hi);
                        else if(!copy(r.begin+static_cast<std::uint32_t>(lo-r.offset),hi-lo,dst+lo))return false;
                    }else{
                        if(parallel_atlas944_&&r.atlas)match_slice944(r,lo,hi);
                        if(!(use_atlas943_&&r.atlas)&&!copy(r.begin+static_cast<std::uint32_t>(lo-r.offset),hi-lo,dst+lo))return false;
                    }'''
assert s.count(old)==2
s=s.replace(old,new)
arel='runtime/ben10/psp_source_atlas_v1142.hpp';z=(a.source/arel).read_text()
z=one(z,'#include "psp_source_mesh_bank_v1132.hpp"','#include "psp_source_mesh_bank_v1132.hpp"\n#include "psp_frozen_atlas_view_v1172.hpp"')
z=one(z,' const Stats&stats()const noexcept{return stats_;}', ''' psp::v1172::View freeze1172()const noexcept{
  const auto b=confirmed_base();
  if(!enabled||!b||std::uint64_t(b)+start_+size_>0x0c000000ull)return {};
  return {b+start_,b+start_+size_,data_.data()+span_at_};
 }
 const Stats&stats()const noexcept{return stats_;}''')
erel='runtime/ben10/psp_source_external_v1140.hpp';e=(a.source/erel).read_text()
e=one(e,'inline ParallelStats parallel{};','inline ParallelStats parallel{};\ninline bool lazy1172=false;\ninline psp::v1172::View frozen1172;\ninline std::uint64_t lazy_plans1172{};')
e=one(e,' if(!mode||revoked.load(std::memory_order_relaxed))return false;++parallel.plans;', ''' if(!mode||revoked.load(std::memory_order_relaxed))return false;++parallel.plans;
 // Geometry-only experiment: select within existing copy workers. The
 // frozen original atlas may be stale, so every slice is compared exactly.
 if(lazy1172&&mode==2u&&!psp::v1146::bank.enabled()){
  frozen1172=psp::v1142::atlas.freeze1172();
  if(frozen1172&&p.select_parallel_atlas_lazy1172(true,&m,[](const void*o,std::uint32_t a,std::size_t n)->const std::uint8_t*{return static_cast<const M*>(o)->raw_pointer(a,n);},
     &frozen1172,&psp::v1172::View::lookup)){++lazy_plans1172;return true;}
 }
''')
mrel='platform/3ds-ben10/main.cpp';m=(a.source/mrel).read_text()
needle='if(psp::v1140::mode)if(auto*hf=std::fopen(PSP_REPORT_ROOT "/v945-fast-equal.flag","rb"))'
assert m.count(needle)==1
m=m.replace(needle,'''if(psp::v1140::mode)if(auto*lf=std::fopen(PSP_REPORT_ROOT "/v1172-lazy-atlas.flag","rb")){std::fclose(lf);psp::v1140::lazy1172=true;}
                        '''+needle)
needle='psp::v1140::report1145(f);'
assert m.count(needle)==1
m=m.replace(needle,needle+'std::fprintf(f,"V1172 lazy_plans=%llu\\n",(unsigned long long)psp::v1140::lazy_plans1172);')
for rel,body in [(rel,s),(other,s),(arel,z),(erel,e),(mrel,m),('runtime/ben10/psp_frozen_atlas_view_v1172.hpp',Path(__file__).with_name('psp_frozen_atlas_view_v1172.hpp').read_text())]:
 out=a.output/rel;out.parent.mkdir(parents=True,exist_ok=True);out.write_text(body)
print('V1172 lazy worker candidate overlay staged, actual original replay pending')
