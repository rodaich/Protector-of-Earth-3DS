#include "psp_ge_runtime.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
using namespace ben10::allegrex;
struct Sink { unsigned triangles=0; std::array<PoeGePipelineVertex,3> v{}; };
static void triangle(void *u,const PoeGePipelineVertex *a,const PoeGePipelineVertex *b,const PoeGePipelineVertex *c) {
    auto &s=*static_cast<Sink*>(u); ++s.triangles; s.v={*a,*b,*c};
}
static std::uint32_t cmd(std::uint8_t op,std::uint32_t p) { return (std::uint32_t(op)<<24)|(p&0x00FFFFFFu); }
static float edge(float ax,float ay,float bx,float by,float px,float py) { return (px-ax)*(by-ay)-(py-ay)*(bx-ax); }
int main(int argc,char **argv) {
    PspMachine machine; PspGeRuntime ge(machine);
    constexpr std::uint32_t list=0x08001000, verts=0x08002000;
    const std::array<float,9> xyz={-0.5f,-0.5f,0.0f,0.5f,-0.5f,0.0f,0.0f,0.5f,0.0f};
    const std::array<std::uint32_t,13> dl={
        cmd(0x10,0x00080000), cmd(0x01,0x002000), cmd(0x12,3u<<7),
        cmd(0x42,0x3F8000),cmd(0x43,0x3F8000),cmd(0x44,0x3F8000),
        cmd(0x45,0),cmd(0x46,0),cmd(0x47,0),
        cmd(0x04,(3u<<16)|3u),cmd(0x0C,0),cmd(0x0C,0),cmd(0x0C,0)
    };
    assert(machine.memory().write_block(verts,reinterpret_cast<const std::uint8_t*>(xyz.data()),sizeof(xyz)));
    assert(machine.memory().write_block(list,reinterpret_cast<const std::uint8_t*>(dl.data()),sizeof(dl)));
    Sink sink; PoeGeExecReport report{};
    const auto result=ge.execute_display_list(list,32,&triangle,&sink,&report);
    assert(result==POE_GE_EXEC_OK);
    assert(report.ended==1&&report.pipeline.triangles_emitted==1&&sink.triangles==1);

    // Host-side reference rasterization of the actual GE pipeline triangle.
    constexpr int W=128,H=128; std::vector<std::uint8_t> pixels(W*H*3,0);
    auto sx=[](float x){return (x*0.5f+0.5f)*float(W-1);};
    auto sy=[](float y){return (1.0f-(y*0.5f+0.5f))*float(H-1);};
    const float ax=sx(sink.v[0].transformed.ndc[0]), ay=sy(sink.v[0].transformed.ndc[1]);
    const float bx=sx(sink.v[1].transformed.ndc[0]), by=sy(sink.v[1].transformed.ndc[1]);
    const float cx=sx(sink.v[2].transformed.ndc[0]), cy=sy(sink.v[2].transformed.ndc[1]);
    const float area=edge(ax,ay,bx,by,cx,cy); assert(std::isfinite(area)&&std::fabs(area)>0.001f);
    unsigned covered=0;
    for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
        const float px=x+0.5f,py=y+0.5f;
        const float w0=edge(bx,by,cx,cy,px,py)/area;
        const float w1=edge(cx,cy,ax,ay,px,py)/area;
        const float w2=edge(ax,ay,bx,by,px,py)/area;
        if(w0>=0&&w1>=0&&w2>=0) {
            const auto i=(std::size_t(y)*W+x)*3; pixels[i]=40;pixels[i+1]=220;pixels[i+2]=80;++covered;
        }
    }
    assert(covered>1000); // proves non-empty pixel output, not merely a draw-call count.
    if(argc>1) {
        std::ofstream ppm(argv[1],std::ios::binary); ppm<<"P6\n"<<W<<" "<<H<<"\n255\n";
        ppm.write(reinterpret_cast<const char*>(pixels.data()),static_cast<std::streamsize>(pixels.size()));
        assert(ppm.good());
    }
    constexpr std::uint32_t texaddr=0x08003000;
    const std::array<std::uint8_t,8> texels={0x1F,0x00,0xE0,0x07,0,0,0xFF,0xFF};
    assert(machine.memory().write_block(texaddr,texels.data(),texels.size()));
    auto &gs=ge.state(); gs.texture_base[0]=texaddr;gs.texture_base_valid=1;
    gs.texture_buffer_width[0]=2;gs.texture_width_valid=1;gs.texture_size[0]=1u|(1u<<8);
    gs.texture_size_valid=1;gs.texture_pixel_format=0;gs.has_texture_pixel_format=1;
    std::array<std::uint8_t,16> rgba{};std::uint16_t tw=0,th=0;
    assert(ge.decode_texture_level(0,false,rgba.data(),rgba.size(),&tw,&th)==POE_GE_TEX_OK);
    assert(tw==2&&th==2&&rgba[0]>245&&rgba[1]<5&&rgba[4]<5&&rgba[5]>245);
    return 0;
}
