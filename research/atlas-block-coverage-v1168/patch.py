#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
def one(s,x,y):
 assert s.count(x)==1,x
 return s.replace(x,y,1)
rel='runtime/ben10/psp_source_external_v1140.hpp';s=(a.source/rel).read_text()
s=one(s,'#include "psp_source_range_proof_v1159.hpp"','#include "psp_source_range_proof_v1159.hpp"\n#include "psp_source_coverage_proof_v1168.hpp"')
s=one(s,'inline bool direct_owner1162=false;','inline bool direct_owner1162=false;\ninline psp::v1168::CoverageProof<psp::v946::LocalWatch> coverage1168;')
s=one(s,'  if(direct_owner1162){','''  if(coverage1168.mode){
   if(coverage1168.revoked()){
    p.select_parallel_atlas944(mode==2u,&m,[](const void*o,std::uint32_t a,std::size_t n)->const std::uint8_t*{return static_cast<const M*>(o)->raw_pointer(a,n);},
     [&](auto a,auto n){++parallel.ranges;auto*q=candidate1145(a,n);if(q)++parallel.candidates;return q;});
    return true;
   }
   p.select_parallel_atlas1162(mode==2u,&m,[](const void*o,std::uint32_t a,std::size_t n)->const std::uint8_t*{return static_cast<const M*>(o)->raw_pointer(a,n);},
    [&](auto a,auto n){++parallel.ranges;auto*q=candidate1145(a,n);auto result=coverage1168.select(m,m.v946_watch(),psp::v1142::atlas,a,n,q);
     if(result.source)++parallel.candidates;return result;},[&]{return coverage1168.revoked();});
   return true;
  }
  if(direct_owner1162){''')
mrel='platform/3ds-ben10/main.cpp';m=(a.source/mrel).read_text()
needle='if(auto*pf=std::fopen(PSP_REPORT_ROOT "/v1162-direct-owner.flag","rb")){std::fclose(pf);psp::v1140::direct_owner1162=true;}'
m=one(m,needle,needle+'''
                            if(auto*cf=std::fopen(PSP_REPORT_ROOT "/v1168-coverage.flag","rb")){std::fclose(cf);psp::v1140::coverage1168.mode=psp::v1140::rangeproof1159.mode;}
''')
m=one(m,'psp::v1140::rangeproof1159.report(f);','psp::v1140::rangeproof1159.report(f);psp::v1140::coverage1168.report(f);')
for rel,body in [(rel,s),(mrel,m),('runtime/ben10/psp_source_coverage_proof_v1168.hpp',Path(__file__).with_name('psp_source_coverage_proof_v1168.hpp').read_text())]:
 out=a.output/rel;out.parent.mkdir(parents=True,exist_ok=True);out.write_text(body)
print('Staged coverage-based proof opt-in overlay, actual build/replay not performed')
