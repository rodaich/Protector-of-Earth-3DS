// Test-only harness for the MIT-licensed CitroGX software PICA vertex model.
// Uses actual picasso-assembled SHBINs, not reimplemented shader arithmetic.
// A disposable local copy exposes Gpu::run and state for exact observations.
#include "pica_parts.hpp"
#include "3ds.h"
#include "shader_layout.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>
namespace pica {
void Gpu::lacks(const char* what) {
    missing_.emplace_back(what);
}
}
struct Shader {
    std::vector<u32> data;
    DVLB_s* parsed{};
    explicit Shader(const char* path){
        std::ifstream file(path,std::ios::binary|std::ios::ate);assert(file);
        const auto size=file.tellg();assert(size>0&&size%4==0);
        data.resize(static_cast<std::size_t>(size)/4);
        file.seekg(0);file.read(reinterpret_cast<char*>(data.data()),size);assert(file);
        parsed=DVLB_ParseFile(data.data(),data.size()*4);assert(parsed&&parsed->numDVLE==1);
    }
    ~Shader(){DVLB_Free(parsed);}
    Shader(const Shader&)=delete;Shader& operator=(const Shader&)=delete;
    void install(pica::Gpu& g)const{
        const auto &p=parsed->DVLP;const auto&e=parsed->DVLE[0];
        assert(p.codeSize<g.code_.size()&&p.opdescSize<g.descriptors_.size());
        std::copy_n(p.codeData,p.codeSize,g.code_.begin());
        for(unsigned i=0;i<p.opdescSize;++i)g.descriptors_[i]=p.opcdescData[2*i];
        g.registers_[pica::VertexEntry]=e.mainOffset;
        constexpr u8 slots[]{0,4,8,12,16,14,22,31,18};u32 map[16],mask=0;
        std::fill(std::begin(map),std::end(map),0x1f1f1f1fu);
        for(unsigned i=0;i<e.outTableSize;++i){
            const auto&o=e.outTableData[i];assert(o.regID<16&&o.type<sizeof(slots));
            mask|=1u<<o.regID;unsigned slot=slots[o.type];
            for(unsigned c=0;c<4;++c)if(o.mask>>c&1u){map[o.regID]=(map[o.regID]&~(255u<<(8*c)))|(slot++<<(8*c));}
        }
        unsigned used=0;for(unsigned i=0;i<16;++i)if(mask>>i&1u)g.registers_[pica::OutputMap+used++]=map[i];
        g.registers_[pica::OutputCount]=used;g.registers_[pica::OutputMask]=mask;
    }
    void constants(pica::Gpu& g)const{
        const auto&e=parsed->DVLE[0];for(unsigned i=0;i<e.constTableSize;++i){
            const auto&c=e.constTableData[i];
            if(c.type==2){assert(c.id<96);for(unsigned j=0;j<4;++j)g.uniforms_[c.id][j]=pica::float24(c.data[j]);}
            else if(c.type==1){assert(c.id<4);g.registers_[pica::Integers+c.id]=c.data[0];}
            else if(c.type==0){assert(c.id<16);const u32 m=1u<<c.id;g.registers_[pica::Bools]=(g.registers_[pica::Bools]&~m)|((c.data[0]&1u)<<c.id);}
            else assert(false);
        }
    }
};
int main(int argc,char**argv){
    assert(argc==3);
    Shader a(argv[1]),b(argv[2]);
    pica::Memory memory;pica::Gpu orig(memory),opt(memory);a.install(orig);b.install(opt);
    std::mt19937 rng(0x43584736);std::uniform_int_distribution<int> vi(-4096,4096);
    // All 512 combinations of original boolean uniforms, including all 16 light masks
    // and raw/packed texture+weight variants. 20 vertices per combination.
    std::uint64_t n[4]{},ins_a[4]{},ins_b[4]{},zero_lights{},nonzero_lights{};
    for(unsigned flags=0;flags<512;++flags){
        for(unsigned sample=0;sample<20;++sample){
            float attrs[16][4]{};
            for(auto&row:attrs)for(auto&f:row)f=pica::shorten(vi(rng)/128.f);
            attrs[0][3]=1.f;attrs[1][3]=0.f;
            for(unsigned i=0;i<4;++i)attrs[3][i]=rng()%256;
            if(flags&VSH_FLAG_raw_uv_bytes511)for(unsigned i=0;i<4;++i)attrs[2][i]=rng()%256;
            else if(flags&VSH_FLAG_raw_uv16_502)for(unsigned i=0;i<4;++i)attrs[2][i]=int(rng()%65536)-32768;
            for(unsigned r=4;r<=5;++r)for(auto&f:attrs[r])f=(flags&VSH_FLAG_raw_weight16_502)?float(int(rng()%65536)-32768):float(rng()%129)/128.f;
            for(auto&row:orig.uniforms_)for(auto&f:row)f=pica::shorten(vi(rng)/1024.f);
            auto&scale=orig.uniforms_[VSH_FVEC_raw_scale496];
            scale[0]=scale[1]=1.f/128.f;scale[2]=scale[3]=1.f/32768.f;
            auto&mat=orig.uniforms_[VSH_FVEC_matsel];for(unsigned i=0;i<3;++i)mat[i]=float(rng()%2);mat[3]=(rng()%2)?1.f:-1.f;
            orig.uniforms_[VSH_FVEC_misc][0]=float(1+rng()%32);
            for(unsigned i=0;i<4;++i){
                auto&att=orig.uniforms_[VSH_FVEC_latt+i];att[0]=1.f;att[1]=0.1f;att[2]=0.01f;att[3]=0.f;
                auto&spot=orig.uniforms_[VSH_FVEC_lspot+i];spot[0]=float(rng()%4);spot[1]=-1.f;spot[2]=float(rng()%2);spot[3]=1.f;
                auto&spec=orig.uniforms_[VSH_FVEC_lspe+i];
                // Exactly the renderer's valid range: RGB unsigned bytes /255, A=0.
                const bool black=(rng()%3)!=0;
                for(unsigned c=0;c<3;++c)spec[c]=black?0.f:pica::shorten(float(1+rng()%255)/255.f);spec[3]=0.f;
                if((flags&VSH_FLAG_light)&&(flags&(VSH_FLAG_l0<<i))){if(black)++zero_lights;else ++nonzero_lights;}

            }
            std::memcpy(opt.uniforms_,orig.uniforms_,sizeof orig.uniforms_);
            orig.registers_[pica::Bools]=opt.registers_[pica::Bools]=flags;
            a.constants(orig);b.constants(opt);
            pica::Vertex va{},vb{};
            unsigned before_a=orig.counters_.instructions,before_b=opt.counters_.instructions;
            orig.run(attrs,va);opt.run(attrs,vb);
            if(std::memcmp(va.slot,vb.slot,sizeof va.slot)){
                std::cerr<<"Mismatch flags="<<flags<<" sample="<<sample<<"\n";
                for(unsigned i=0;i<pica::Slots;++i)if(pica::toBits(va.slot[i])!=pica::toBits(vb.slot[i]))std::cerr<<i<<": "<<std::hex<<pica::toBits(va.slot[i])<<" vs "<<pica::toBits(vb.slot[i])<<std::dec<<"\n";
                return 1;
            }
            assert(orig.missing_.empty()&&opt.missing_.empty());
            const unsigned group=((flags&VSH_FLAG_skin)?2u:0u)|((flags&VSH_FLAG_light)?1u:0u);
            ++n[group];ins_a[group]+=orig.counters_.instructions-before_a;ins_b[group]+=opt.counters_.instructions-before_b;
        }
    }
    std::cout<<"active_zero_specular="<<zero_lights<<" active_nonzero_specular="<<nonzero_lights<<"\n";
    for(unsigned g=0;g<4;++g)std::cout<<"skin="<<(g>>1)<<" light="<<(g&1)<<" exact="<<n[g]<<" original_instructions="<<ins_a[g]<<" optimized_instructions="<<ins_b[g]<<"\n";
}
