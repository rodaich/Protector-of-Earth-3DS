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
bool can_pack(const Layout& l,unsigned count,unsigned stride) noexcept {
    if(!count||l.through||l.morphs>1||!l.size||l.weights>8||stride!=(l.weights?68u:36u))return false;
    auto valid=[&](unsigned off,unsigned f,unsigned n){return f<=3 && (f==0 || (off<=l.size && step(f)*n<=l.size-off));};
    if(!valid(l.pos_offset,l.pos_format,3)||!valid(l.normal_offset,l.normal_format,3)||!valid(l.uv_offset,l.uv_format,2)||
       (l.weights&&!valid(l.weight_offset,l.weight_format,l.weights)))return false;
    if(l.color_format>=4 && (l.color_offset>l.size || (l.color_format==7?4u:2u)>l.size-l.color_offset))return false;
    return true;
}
template<class Layout>
bool pack_reference(const Layout& l,const std::uint8_t* raw,unsigned count,std::uint8_t* out,unsigned stride,
          const float* defaults,const std::uint8_t* default_color,const float* default_weights) noexcept {
    if(!raw||!out||!can_pack(l,count,stride))return false;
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
// V484: write exact final bytes directly. Incomplete/default components retain
// original bit patterns, including signed zero/NaNs; no approximate conversions.
enum class V484Mode:unsigned{Off,Audit,Direct};
struct V484Stats{std::uint64_t calls{},vertices{},audits{},mismatch{},float_components{},quantized_components{},weight_vertices{};};
inline V484Mode v484_mode=V484Mode::Off;
inline V484Stats v484_stats{};
inline bool v484_revoked=false;
struct V484LayoutBin{unsigned key{};std::uint64_t calls{},vertices{};};
inline V484LayoutBin v484_bins[64]{};
inline std::uint64_t v484_bin_overflow{};
template<class Layout>
void v484_profile_layout(const Layout& l,unsigned count)noexcept{
    const unsigned key=1u+(l.pos_format|(l.normal_format<<2)|(l.uv_format<<4)|
        (l.color_format<<6)|(l.weights<<9)|(l.weight_format<<13));
    const unsigned start=(key*0x9e3779b9u)>>26;
    for(unsigned i=0;i<64;++i){
        auto& b=v484_bins[(start+i)&63u];
        if(!b.key||b.key==key){b.key=key;++b.calls;b.vertices+=count;return;}
    }
    v484_bin_overflow+=count;
}
template<unsigned N,bool Signed>
inline void direct_components(std::uint8_t* dst,const std::uint8_t* raw,unsigned fmt,const float* def) noexcept {
    if(fmt==3){std::memcpy(dst,raw,N*4u);return;}
    if(!fmt){std::memcpy(dst,def,N*4u);return;}
    if(fmt==1){
        for(unsigned i=0;i<N;++i){
            const float v=(Signed?float(static_cast<std::int8_t>(raw[i])):float(raw[i]))*(1.0f/128.0f);
            std::memcpy(dst+4u*i,&v,4u);
        }
    }else{
        for(unsigned i=0;i<N;++i){
            const auto x=std::uint16_t(raw[2u*i]|(unsigned(raw[2u*i+1])<<8));
            const float v=(Signed?float(static_cast<std::int16_t>(x)):float(x))*(1.0f/32768.0f);
            std::memcpy(dst+4u*i,&v,4u);
        }
    }
}
template<class Layout>
inline void direct_one(const Layout& l,const std::uint8_t* raw,std::uint8_t* out,
                       const float* defaults,const std::uint8_t* rgba,const float* weight_defaults) noexcept{
    direct_components<3,true>(out,l.pos_format?raw+l.pos_offset:raw,l.pos_format,defaults);
    direct_components<3,true>(out+12,l.normal_format?raw+l.normal_offset:raw,l.normal_format,defaults+3);
    direct_components<2,false>(out+24,l.uv_format?raw+l.uv_offset:raw,l.uv_format,defaults+6);
    if(l.color_format>=4)color(out+32,raw+l.color_offset,l.color_format);
    else std::memcpy(out+32,rgba,4u);
    if(l.weights){
        const unsigned n=l.weights,fmt=l.weight_format;
        if(!fmt){std::memcpy(out+36,weight_defaults,32u);return;}
        const auto* w=raw+l.weight_offset;
        if(fmt==3)std::memcpy(out+36,w,n*4u);
        else if(fmt==1){
            for(unsigned j=0;j<n;++j){const float v=float(w[j])*(1.0f/128.0f);std::memcpy(out+36+j*4u,&v,4u);}
        }else{
            for(unsigned j=0;j<n;++j){const auto x=std::uint16_t(w[2u*j]|(unsigned(w[2u*j+1])<<8));const float v=float(x)*(1.0f/32768.0f);std::memcpy(out+36+j*4u,&v,4u);}
        }
        if(n<8u)std::memcpy(out+36+n*4u,weight_defaults+n,(8u-n)*4u);
    }
}
template<class Layout>
bool pack(const Layout& l,const std::uint8_t* raw,unsigned count,std::uint8_t* out,unsigned stride,
          const float* defaults,const std::uint8_t* rgba,const float* weight_defaults) noexcept{
    if(v484_mode==V484Mode::Off||v484_revoked)return pack_reference(l,raw,count,out,stride,defaults,rgba,weight_defaults);
    if(!raw||!out||!can_pack(l,count,stride))return false;
    auto& s=v484_stats;++s.calls;s.vertices+=count;
    const auto f=[&](unsigned fmt,unsigned n){
        if(fmt==3)s.float_components+=std::uint64_t(n)*count;
        else if(fmt)s.quantized_components+=std::uint64_t(n)*count;
    };
    f(l.pos_format,3);f(l.normal_format,3);f(l.uv_format,2);if(l.weights){s.weight_vertices+=count;f(l.weight_format,l.weights);}
    if(v484_mode==V484Mode::Audit){
        v484_profile_layout(l,count);
        // Compare each complete output vertex, before it is seen by the GPU.
        std::uint8_t reference[68];
        for(unsigned i=0;i<count;++i,raw+=l.size,out+=stride){
            direct_one(l,raw,out,defaults,rgba,weight_defaults);
            pack_reference(l,raw,1,reference,stride,defaults,rgba,weight_defaults);
            ++s.audits;
            if(std::memcmp(out,reference,stride)){++s.mismatch;v484_revoked=true;std::memcpy(out,reference,stride);}
        }
    }else{
        for(unsigned i=0;i<count;++i,raw+=l.size,out+=stride)direct_one(l,raw,out,defaults,rgba,weight_defaults);
    }
    return true;
}
// Tiny translucent, depth-write-disabled model effects are an opt-in visual
// tradeoff; never suppress UI, clears, unblended or depth-writing geometry.
inline bool omit_effect(bool enabled,bool through,bool clear,bool textured,bool blend,bool depth_write,bool alpha_test,bool triangles,unsigned count) noexcept {
    return enabled&&!through&&!clear&&textured&&blend&&!depth_write&&!alpha_test&&triangles&&count<=12u;
}
}
