from pathlib import Path
import sys
cpp,hpp=map(Path,sys.argv[1:]);s=cpp.read_text();h=hpp.read_text()
def change(t,a,b):
 assert t.count(a)==1,(a[:100],t.count(a));return t.replace(a,b,1)
def c(a,b):
 global s;s=change(s,a,b)
def q(a,b):
 global h;h=change(h,a,b)
q('        int skin{-1}, light{-1}, lights[4]{-1, -1, -1, -1};','        int skin{-1}, light{-1}, lights[4]{-1, -1, -1, -1};\n        int raw_scale496{-1};')
q('    unsigned raw_stride495_{},raw_count495_{},raw_vtype495_{0xffffffffu};','    unsigned raw_stride495_{},raw_count495_{},raw_vtype495_{0xffffffffu};\n    std::array<float,4> raw_scale496_{{1.f,1.f,1.f,1.f}};')
c('    u_.skin = loc("skin"); u_.light = loc("light");','    u_.skin = loc("skin"); u_.light = loc("light");u_.raw_scale496=loc("raw_scale496");')
c('    AttrInfo_Init(&raw_attr495_);raw_fixed495_.fill(-1);','    AttrInfo_Init(&raw_attr495_);raw_fixed495_.fill(-1);raw_scale496_.fill(1.f);')
c('        const auto fmt=a.fmt==psp::v491::Format::F32?GPU_FLOAT:GPU_UNSIGNED_BYTE;','''        const auto fmt=a.fmt==psp::v491::Format::F32?GPU_FLOAT:
                       a.fmt==psp::v491::Format::S8?GPU_BYTE:
                       a.fmt==psp::v491::Format::S16?GPU_SHORT:GPU_UNSIGNED_BYTE;
        if(a.shader_reg<3u)raw_scale496_[a.shader_reg]=a.scale;
        if(a.shader_reg>=4u)raw_scale496_[3]=a.scale;''')
c('    if(raw_mode495_ && layout.pos_format==3u&&layout.normal_format==3u&&layout.uv_format==3u&&\n       layout.color_format==7u&&(!layout.weights||layout.weight_format==3u)&&','''    if(raw_mode495_ && layout.pos_format&&layout.normal_format&&(layout.uv_format==1u||layout.uv_format==3u)&&
       layout.color_format==7u&&(!layout.weights||layout.weight_format==1u||layout.weight_format==3u)&&''')
c('    const bool raw495=raw_mode495_==2u&&raw_source495;','    const bool raw495=raw_mode495_==2u&&raw_source495&&u_.raw_scale496>=0;')
c('    set_bool(u_.skin, false);','    set_bool(u_.skin, false);\n    set_uniform(u_.raw_scale496,1.f,1.f,1.f,1.f);')
c('        if (start) set_model_uniforms(regs, layout, textured, scale_u, scale_v);','''        if(start){
            if(raw495)set_uniform(u_.raw_scale496,raw_scale496_[0],raw_scale496_[1],raw_scale496_[2],raw_scale496_[3]);
            else set_uniform(u_.raw_scale496,1.f,1.f,1.f,1.f);
            set_model_uniforms(regs, layout, textured, scale_u, scale_v);
        }''')
cpp.write_text(s);hpp.write_text(h)
print('V496 quantized raw eligible subset; scale set per exact batch, legacy fallback retained')
