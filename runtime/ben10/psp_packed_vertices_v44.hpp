#pragma once
// Exact transformed (single-morph) vertex decode into the final PICA stride.
// The layout comes from GE vertex_layout; unsupported layouts fall back.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace psp::v44 {
inline unsigned step(unsigned f) noexcept {return f==1?1:f==2?2:f==3?4:0;}
template<unsigned N,bool Signed>
inline void components(float* dst,const std::uint8_t* p,unsigned fmt) noexcept {
    switch(fmt) {
    case 1: for(unsigned i=0;i<N;++i) dst[i]=(Signed?float(static_cast<std::int8_t>(p[i])):float(p[i]))*(1.0f/128.0f); break;
    case 2: for(unsigned i=0;i<N;++i){const auto v=std::uint16_t(p[2*i]|(unsigned(p[2*i+1])<<8));dst[i]=(Signed?float(static_cast<std::int16_t>(v)):float(v))*(1.0f/32768.0f);}break;
    case 3: std::memcpy(dst,p,N*sizeof(float));break;
    default: break;
    }
}
inline void color(std::uint8_t* dst,const std::uint8_t* p,unsigned fmt) noexcept {
    if(fmt==7){std::memcpy(dst,p,4);return;}
    const unsigned c=p[0]|(unsigned(p[1])<<8);
    auto ex=[](unsigned x,unsigned bits){return std::uint8_t((x<<(8-bits))|(x>>(2*bits-8)));};
    if(fmt==4){dst[0]=ex(c&31,5);dst[1]=ex((c>>5)&63,6);dst[2]=ex((c>>11)&31,5);dst[3]=255;}
    else if(fmt==5){dst[0]=ex(c&31,5);dst[1]=ex((c>>5)&31,5);dst[2]=ex((c>>10)&31,5);dst[3]=c&32768?255:0;}
    else {for(unsigned i=0;i<4;++i)dst[i]=std::uint8_t(((c>>(4*i))&15)*17);}
}
template<class Layout>
bool pack(const Layout& l,const std::uint8_t* raw,unsigned count,std::uint8_t* out,unsigned stride,
          const float* defaults,const std::uint8_t* default_color,const float* default_weights) noexcept {
    if(!raw||!out||!count||l.through||l.morphs>1||!l.size||l.weights>8||stride!=(l.weights?68u:36u))return false;
    auto valid=[&](unsigned off,unsigned f,unsigned n){return f<=3 && (f==0 || (off<=l.size && step(f)*n<=l.size-off));};
    if(!valid(l.pos_offset,l.pos_format,3)||!valid(l.normal_offset,l.normal_format,3)||!valid(l.uv_offset,l.uv_format,2)||
       (l.weights&&!valid(l.weight_offset,l.weight_format,l.weights)))return false;
    if(l.color_format>=4 && (l.color_offset>l.size || (l.color_format==7?4u:2u)>l.size-l.color_offset))return false;
    for(unsigned i=0;i<count;++i,raw+=l.size,out+=stride) {
        // 8 float components, RGBA8 and optionally 8 float weights.
        float f[8];std::memcpy(f,defaults,sizeof f);
        if(l.pos_format)components<3,true>(f,raw+l.pos_offset,l.pos_format);
        if(l.normal_format)components<3,true>(f+3,raw+l.normal_offset,l.normal_format);
        if(l.uv_format)components<2,false>(f+6,raw+l.uv_offset,l.uv_format);
        std::memcpy(out,f,32);
        if(l.color_format>=4)color(out+32,raw+l.color_offset,l.color_format);
        else std::memcpy(out+32,default_color,4);
        if(l.weights) {
            float w[8];std::memcpy(w,default_weights,sizeof w);
            const unsigned n=l.weights, e=step(l.weight_format);
            if(e) for(unsigned j=0;j<n;++j)components<1,false>(w+j,raw+l.weight_offset+j*e,l.weight_format);
            std::memcpy(out+36,w,32);
        }
    }
    return true;
}
// Tiny translucent, depth-write-disabled model effects are an opt-in visual
// tradeoff; never suppress UI, clears, unblended or depth-writing geometry.
inline bool omit_effect(bool enabled,bool through,bool clear,bool textured,bool blend,bool depth_write,bool alpha_test,bool triangles,unsigned count) noexcept {
    return enabled&&!through&&!clear&&textured&&blend&&!depth_write&&!alpha_test&&triangles&&count<=12u;
}
}
