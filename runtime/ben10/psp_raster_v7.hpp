#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ben10::raster_v7 {
struct Point { float x, y; };
struct Span { int first, last; };

// Conservative half-plane clipping. Only use finite, bounded screen
// coordinates, normal float area, and integer pixel centres. The original
// float barycentric tests remain authoritative for every candidate pixel.
class RowClip {
    struct Edge { double slope{}, offset{}; int direction{}; };
    std::array<Edge,3> edges_{};
    bool active_{};
public:
    RowClip(Point a, Point b, Point c, float area, int x0, int x1, int y0, int y1) {
        if(x0<0 || y0<0 || x1>1023 || y1>1023 ||
           x1-x0<32 || y1-y0<4 || !std::isfinite(area) || std::fabs(area)<1.0f) return;
        for(auto p:{a,b,c})
            if(!std::isfinite(p.x)||!std::isfinite(p.y)||std::fabs(p.x)>2048.f||std::fabs(p.y)>2048.f) return;
        const double exact=(double(b.x)-a.x)*(double(c.y)-a.y)-(double(b.y)-a.y)*(double(c.x)-a.x);
        if((exact>0)!=(area>0) || exact==0) return;
        const double sign=area>0?1.0:-1.0;
        // Bound all coordinate differences involved in the reference edge
        // products; 128 float epsilons times this squared scale covers
        // subtraction/multiply/area/reciprocal and w2 cancellation errors.
        const double extent=std::max({1.0,
            double(std::max({a.x,b.x,c.x,float(x1)+0.5f}))-std::min({a.x,b.x,c.x,float(x0)+0.5f}),
            double(std::max({a.y,b.y,c.y,float(y1)+0.5f}))-std::min({a.y,b.y,c.y,float(y0)+0.5f})});
        const double margin=4.0+128.0*0x1p-23*extent*extent;
        if(std::fabs(exact-double(area))>margin || std::fabs(exact)<margin) return;
        const std::array<Point,3> p={a,b,c};
        for(unsigned i=0;i<3;++i) {
            const auto u=p[i],v=p[(i+1)%3];
            const double A=sign*(double(u.y)-v.y);
            const double B=sign*(double(v.x)-u.x);
            const double C=sign*(double(u.x)*v.y-double(u.y)*v.x);
            // Nearly horizontal edges offer no useful X restriction.
            if(std::fabs(A)<1e-6) continue;
            edges_[i]={-B/A,(-margin-C)/A-0.5,A>0?1:-1};
        }
        active_=true;
    }
    bool active() const { return active_; }
    Span row(int y,int first,int last) const {
        if(!active_) return {first,last};
        const double py=double(y)+0.5;
        for(const auto &e:edges_) {
            if(!e.direction) continue;
            const double x=e.slope*py+e.offset;
            // Round outward by at least one pixel and compare before casting.
            if(e.direction>0) {
                if(x>last+2.0) return {first,first-1};
                if(x>first+1.0) first=static_cast<int>(x)-1;
            } else {
                if(x<first-2.0) return {first,first-1};
                if(x<last-1.0) last=static_cast<int>(x)+1;
            }
            if(first>last) return {first,first-1};
        }
        return {first,last};
    }
};

// Matches the existing opaque fragment store, including the alpha/stencil
// bits. packed is computed once per sprite using the renderer's own pack().
inline void fill_opaque(std::uint8_t *p,std::uint32_t count,unsigned format,std::uint32_t packed) {
    if(format==3u) {
        for(std::uint32_t i=0;i<count;++i,p+=4) {
            p[0]=static_cast<std::uint8_t>(packed);
            p[1]=static_cast<std::uint8_t>(packed>>8);
            p[2]=static_cast<std::uint8_t>(packed>>16);
        }
    } else {
        const std::uint16_t alpha=format==1u?0x8000u:format==2u?0xF000u:0u;
        const auto rgb=static_cast<std::uint16_t>(packed&~alpha);
        for(std::uint32_t i=0;i<count;++i,p+=2) {
            std::uint16_t value=rgb;
            if(alpha) {
                std::uint16_t old; std::memcpy(&old,p,2);
                value=static_cast<std::uint16_t>(value|(old&alpha));
            }
            std::memcpy(p,&value,2);
        }
    }
}
}
