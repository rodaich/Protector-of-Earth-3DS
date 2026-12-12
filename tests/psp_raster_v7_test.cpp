#include "../runtime/ben10/psp_raster_v7.hpp"
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
#include <limits>
using ben10::raster_v7::Point;
using ben10::raster_v7::RowClip;

static float area(Point a,Point b,Point c) {
    return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
static bool covered(Point a,Point b,Point c,float inv,int x,int y) {
    const float px=x+0.5f,py=y+0.5f;
    const float w0=((b.x-px)*(c.y-py)-(b.y-py)*(c.x-px))*inv;
    const float w1=((c.x-px)*(a.y-py)-(c.y-py)*(a.x-px))*inv;
    const float w2=1.f-w0-w1;
    return !(w0<0.f||w1<0.f||w2<0.f);
}
struct Counters { std::uint64_t candidates{}, skipped{}, accepted{}, active{}; };
static void check(Point a,Point b,Point c,Counters &stats,int sw=480,int sh=272) {
    const auto ar=area(a,b,c);
    if(ar==0||!std::isfinite(ar)) return;
    const auto inv=1.f/ar;
    const int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
    const int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
    const int x1=std::min(sw-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
    const int y1=std::min(sh-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
    if(x0>x1||y0>y1) return;
    RowClip clip(a,b,c,ar,x0,x1,y0,y1);
    if(clip.active()) ++stats.active;
    for(int y=y0;y<=y1;++y) {
        const auto span=clip.row(y,x0,x1);
        assert(span.first>=x0 && span.last<=x1);
        for(int x=x0;x<=x1;++x) {
            const bool in=covered(a,b,c,inv,x,y);
            const bool skipped=x<span.first||x>span.last;
            ++stats.candidates;
            if(skipped) { ++stats.skipped; assert(!in); }
            if(in) ++stats.accepted;
        }
    }
}
int main(){
    Counters synthetic;
    check({5,5},{470,260},{465,270},synthetic);
    check({470,260},{5,5},{465,270},synthetic);
    check({10,10},{470,10},{10,260},synthetic);
    assert(synthetic.active==3 && synthetic.skipped>synthetic.candidates/2);
    std::printf("Synthetic triangles: %llu candidates, %llu skipped (%.2f%%), %llu covered\n",
        (unsigned long long)synthetic.candidates,(unsigned long long)synthetic.skipped,
        100.0*double(synthetic.skipped)/synthetic.candidates,(unsigned long long)synthetic.accepted);
    std::mt19937 rng(0x7e57);
    std::uniform_real_distribution<float> x(-150,630),y(-100,370),outer(-2048,2048),jitter(-0.05f,0.05f);
    Counters fuzz;
    for(int i=0;i<3000;++i) {
        Point a{x(rng),y(rng)},b{x(rng),y(rng)},c{x(rng),y(rng)};
        if(i%5==0) c={a.x+(b.x-a.x)*0.6f+jitter(rng),a.y+(b.y-a.y)*0.6f+jitter(rng)};
        if(i%7==0) b.y=a.y+jitter(rng);
        if(i%11==0) a={outer(rng),outer(rng)};
        if(i%13==0) std::swap(a,b);
        check(a,b,c,fuzz);
    }
    assert(fuzz.active>100 && fuzz.skipped>0);
    std::printf("Randomized coverage: %llu candidate pixels, %llu safely skipped; %llu active triangles\n",
        (unsigned long long)fuzz.candidates,(unsigned long long)fuzz.skipped,(unsigned long long)fuzz.active);
    RowClip fallback({0,0},{10000,0},{0,100},1000000.f,0,479,0,271);
    assert(!fallback.active());
    RowClip nan({0,0},{100,0},{0,100},std::numeric_limits<float>::quiet_NaN(),0,100,0,100);
    assert(!nan.active());
    // Check every possible packed 16-bit old pixel plus randomized RGBA8888.
    for(unsigned fmt=0;fmt<4;++fmt) {
        const unsigned bpp=fmt==3?4:2;
        constexpr unsigned n=65536;
        std::vector<std::uint8_t> buf(n*bpp+2),expected=buf;
        auto *dst=buf.data()+1; auto *ref=expected.data()+1; // unaligned span
        for(unsigned i=0;i<n;++i) {
            const std::uint32_t old=fmt==3?rng():i;
            std::memcpy(dst+i*bpp,&old,bpp);
            std::memcpy(ref+i*bpp,&old,bpp);
        }
        const std::uint32_t packed=rng();
        for(unsigned i=0;i<n;++i) {
            std::uint32_t old=0;std::memcpy(&old,ref+i*bpp,bpp);
            const std::uint32_t mask=fmt==3?0xff000000u:fmt==2?0xf000u:fmt==1?0x8000u:0u;
            const auto value=(packed&~mask)|(old&mask);
            std::memcpy(ref+i*bpp,&value,bpp);
        }
        ben10::raster_v7::fill_opaque(dst,n,fmt,packed);
        assert(buf==expected);
    }
    std::puts("Opaque fill byte-exact for all 4 framebuffer formats");
}
