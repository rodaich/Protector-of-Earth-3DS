from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
t=one(t,'#include "psp_index_compact_v522.hpp"','#include "psp_index_compact_v522.hpp"\n#include "psp_strip_census_v533.hpp"')
t=one(t,'    bool compact_mode522()const{return compact522_;}','    bool census_mode533()const{return census533_;}\n    const psp::v533::Stats& census_stats533()const{return strips533_.stats;}\n    bool compact_mode522()const{return compact522_;}')
t=one(t,'    bool compact522_{},physical_budget523_{};','    bool census533_{};\n    psp::v533::Census strips533_{};\n    bool compact522_{},physical_budget523_{};')
a='    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v522-index-compact.flag","rb"))'
s=one(s,a,'    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v533-strip-census.flag","rb")){census533_=std::fgetc(f)==\'P\';std::fclose(f);}\n'+a)
a='    const auto count = batch_index_count_;\n    const bool use_array517='
s=one(s,a,'    const auto count = batch_index_count_;\n    if(census533_)strips533_.flush(count);\n    const bool use_array517=')
a='        if(arrays_pending517_.try_first(arrays_mode517_,batch_index_count_,base,count,top)){'
s=one(s,a,'        if(census533_)strips533_.note(top==psp::v517::Topology::Strip,base,count,batch_index_count_);\n'+a)
a='        materialize_arrays517();\n        auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_cursor522_.physical) + batch_index_count_;'
s=one(s,a,'        if(census533_)strips533_.other_draw();\n'+a)
c.write_text(s);h.write_text(t)
print('V533 read-only original multi-strip index census, no GPU command change')
