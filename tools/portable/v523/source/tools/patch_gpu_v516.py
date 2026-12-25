from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
t=one(t,'    unsigned raw_mode495_{};','    bool indices516_{};\n    std::uint64_t indices_calls516_{},indices_vertices516_{},indices_words516_{};\n    unsigned raw_mode495_{};')
t=one(t,'    unsigned raw_vertex_mode495()const{return raw_mode495_;}','    bool indices_mode516()const{return indices516_;}\n    std::uint64_t indices_calls516()const{return indices_calls516_;}\n    std::uint64_t indices_vertices516()const{return indices_vertices516_;}\n    std::uint64_t indices_words516()const{return indices_words516_;}\n    unsigned raw_vertex_mode495()const{return raw_mode495_;}')
s=one(s,'#include "psp_v53.hpp"','#include "psp_v53.hpp"\n#include "psp_sequential_stm_v516.hpp"')
s=one(s,'    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v329-quiet-gpu.flag","rb"))','    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v516-index-stm.flag","rb")){indices516_=std::fgetc(f)==\'P\';std::fclose(f);}\n    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v329-quiet-gpu.flag","rb"))')
s=one(s,'const auto size=psp::v53::emit(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan);','const auto size=indices516_ ? psp::v516::emit(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan) : psp::v53::emit(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan);\n        if(indices516_&&count>=32&&base<=65535u&&count<=65536u-base){++indices_calls516_;indices_vertices516_+=count;indices_words516_+=size;}')
c.write_text(s);h.write_text(t)
