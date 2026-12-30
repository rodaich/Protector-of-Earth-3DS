#!/usr/bin/env python3
"""Stage V1161 opt-in audit/fast inverse lookup; no original assets."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
h=a.source/'runtime/ben10/psp_source_atlas_v1142.hpp'
m=a.source/'platform/3ds-ben10/main.cpp'
def one(s,old,new):
 assert s.count(old)==1,old
 return s.replace(old,new,1)
s=h.read_text()
s=one(s,'#include "psp_source_mesh_bank_v1132.hpp"','#include "psp_source_mesh_bank_v1132.hpp"\n#include "psp_atlas_offset_index_v1161.hpp"')
s=one(s,' Stats stats_{};',' Stats stats_{};\n psp::v1161::OffsetIndex<> offset_index_;\n mutable std::uint64_t offset_queries_{},offset_audits_{},offset_mismatch_{},offset_hits_{};\n mutable bool offset_revoked_{};')
s=one(s,' bool enabled{};',' bool enabled{};unsigned offset_mode{};')
s=one(s,'stats_.records=map_.size();enabled=true;return true;', 'stats_.records=map_.size();if(!offset_index_.build(map_.size(),[&](auto i){return map_[i].offset;}))return false;enabled=true;return true;')
s=one(s,'const psp::v1132::Record* find_exact_record(', 'const psp::v1132::Record* find_exact_record_reference(')
s=one(s,' const Stats&stats()const noexcept{return stats_;}', ''' const psp::v1132::Record* find_exact_record(const psp::v1132::Key&key,const std::uint8_t*raw,std::size_t n,const psp::v1132::Bank&bank)const noexcept{
  if(!offset_mode||offset_revoked_)return find_exact_record_reference(key,raw,n,bank);
  ++offset_queries_;
  const psp::v1132::Record*result=nullptr;
  if(enabled&&raw&&n){
   auto a=reinterpret_cast<std::uintptr_t>(raw),b=reinterpret_cast<std::uintptr_t>(data_.data()+span_at_);
   if(a>=b&&a-b<size_&&n<=size_-(a-b)){
    const auto off=start_+static_cast<std::uint32_t>(a-b);
    const auto slot=offset_index_.find(off,[&](auto i){return map_[i].offset;},[&](auto i){const auto&e=map_[i];return e.key==key&&e.n==n&&e.source_id!=~0u;});
    if(slot!=psp::v1161::OffsetIndex<>::invalid)result=bank.source_record(map_[slot].source_id);
   }
  }
  if(result)++offset_hits_;
  if(offset_mode==1u||(offset_queries_&63u)==1u){
   ++offset_audits_;const auto*old=find_exact_record_reference(key,raw,n,bank);
   if(old!=result){++offset_mismatch_;offset_revoked_=true;return old;}
  }
  return result;
 }
 void report_offset1161(FILE*f)const noexcept{if(f)std::fprintf(f,"V1161 mode=%u queries=%llu hits=%llu audits=%llu mismatch=%llu revoked=%u\\n",offset_mode,(unsigned long long)offset_queries_,(unsigned long long)offset_hits_,(unsigned long long)offset_audits_,(unsigned long long)offset_mismatch_,offset_revoked_?1u:0u);}
 const Stats&stats()const noexcept{return stats_;}''')
t=m.read_text()
old='psp::v1142::atlas.bind_bank(psp::v1132::bank);}'
t=one(t,old,'''psp::v1142::atlas.bind_bank(psp::v1132::bank);
                                if(auto*of=std::fopen(PSP_REPORT_ROOT "/v1161-atlas-offset.flag","rb")){const int c=std::fgetc(of);std::fclose(of);psp::v1142::atlas.offset_mode=c=='A'?1u:c=='P'?2u:0u;}
                            }''')
print([line for line in t.splitlines() if 'psp::v1142::atlas.report' in line])
needle='psp::v1142::atlas.report(f);'
assert t.count(needle)==1
t=one(t,needle,needle+'psp::v1142::atlas.report_offset1161(f);')
for rel,content in [('runtime/ben10/psp_source_atlas_v1142.hpp',s),('platform/3ds-ben10/main.cpp',t),('runtime/ben10/psp_atlas_offset_index_v1161.hpp',Path(__file__).with_name('psp_atlas_offset_index_v1161.hpp').read_text())]:
 out=a.output/rel;out.parent.mkdir(parents=True,exist_ok=True);out.write_text(content)
print('V1161 opt-in overlay staged, actual audit and benchmark pending')
