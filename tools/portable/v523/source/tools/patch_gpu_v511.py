from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
def cpp(a,b):
 global s;s=one(s,a,b)
def hpp(a,b):
 global t;t=one(t,a,b)
hpp('raw_weight16_502{-1};','raw_weight16_502{-1},raw_uv_bytes511{-1};')
hpp('    unsigned raw_mode495_{};','    bool raw_uv_bytes511_{};\n    std::uint64_t raw_uv_calls511_{};\n    unsigned raw_mode495_{};')
hpp('    unsigned raw_vertex_mode495()const{return raw_mode495_;}','    unsigned raw_vertex_mode495()const{return raw_mode495_;}\n    bool raw_uv_bytes511()const{return raw_uv_bytes511_;}\n    std::uint64_t raw_uv_calls511()const{return raw_uv_calls511_;}')
cpp('GpuRenderer::GpuRenderer() {','''GpuRenderer::GpuRenderer() {
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v511-uv-bytes.flag","rb")){
        raw_uv_bytes511_=std::fgetc(f)=='P';std::fclose(f);
    }''')
cpp('u_.raw_weight16_502=loc("raw_weight16_502");','u_.raw_weight16_502=loc("raw_weight16_502");u_.raw_uv_bytes511=loc("raw_uv_bytes511");')
cpp('AttrInfo_AddLoader(&raw_attr495_,a.shader_reg,fmt,a.count);','''const bool bytes511=raw_uv_bytes511_&&u_.raw_uv_bytes511>=0&&a.shader_reg==2u&&a.fmt==psp::v491::Format::U16;
        // These four original layouts place UV16 at offset 0 or 16. Its
        // two little-endian shorts are four adjacent unsigned byte lanes.
        AttrInfo_AddLoader(&raw_attr495_,a.shader_reg,bytes511?GPU_UNSIGNED_BYTE:fmt,bytes511?4u:a.count);''')
cpp('set_bool(u_.raw_uv16_502,false);set_bool(u_.raw_weight16_502,false);','set_bool(u_.raw_uv16_502,false);set_bool(u_.raw_weight16_502,false);set_bool(u_.raw_uv_bytes511,false);')
cpp('set_bool(u_.raw_uv16_502,raw495&&raw_uv16_502_);','set_bool(u_.raw_uv16_502,raw495&&raw_uv16_502_);\n            set_bool(u_.raw_uv_bytes511,raw495&&raw_uv16_502_&&raw_uv_bytes511_);')
cpp('++raw_stats495_.used;','++raw_stats495_.used;\n        if(raw_uv_bytes511_&&u_.raw_uv_bytes511>=0&&layout.uv_format==2u)++raw_uv_calls511_;')
c.write_text(s);h.write_text(t)
