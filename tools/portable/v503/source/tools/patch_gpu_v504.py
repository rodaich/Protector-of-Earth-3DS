from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
def cpp(a,b):
 global s;s=one(s,a,b)
def hpp(a,b):
 global t;t=one(t,a,b)
hpp('#include "psp_raw_vertex_v491.hpp"','#include "psp_raw_vertex_v491.hpp"\n#include "psp_raw_policy_v504.hpp"')
hpp('    unsigned raw_mode495_{};','    psp::v504::Mode raw_policy504_{psp::v504::Mode::All};\n    psp::v504::Census raw_census504_;\n    unsigned raw_mode495_{};')
hpp('    unsigned raw_vertex_mode495()const{return raw_mode495_;}','    unsigned raw_vertex_mode495()const{return raw_mode495_;}\n    unsigned raw_policy504()const{return static_cast<unsigned>(raw_policy504_);}\n    const psp::v504::Census& raw_census504()const{return raw_census504_;}')
cpp('GpuRenderer::GpuRenderer() {','''GpuRenderer::GpuRenderer() {
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v504-hybrid.flag","rb")){
        raw_policy504_=psp::v504::parse(std::fgetc(f));std::fclose(f);
    }''')
cpp('''       layout.morphs==1u&&!layout.through&&
       std::uint64_t(n)*normal_stride495<=transient_vertex_bytes_){''','''       layout.morphs==1u&&!layout.through&&
       (raw_mode495_==1u||psp::v504::selected(raw_policy504_,sig502,n))&&
       std::uint64_t(n)*normal_stride495<=transient_vertex_bytes_){''')
cpp('''                ++raw_stats495_.eligible;raw_stats495_.vertices+=n;''','''                if(raw_mode495_==1u)raw_census504_.record(sig502,n,layout.size,normal_stride495);
                ++raw_stats495_.eligible;raw_stats495_.vertices+=n;''')
c.write_text(s);h.write_text(t)
print('V504 optional hybrid selection and audit-only size census')
