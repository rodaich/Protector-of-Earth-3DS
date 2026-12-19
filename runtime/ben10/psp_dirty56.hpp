#pragma once
#include <algorithm>
#include <cstdint>
namespace psp::v56 {
// Linear vertex pools occupy the final 512 KiB. Coalesce nearby writes,
// limiting GSP IPC to four requests per pool even for scattered draws.
struct Dirty {
    struct Range { unsigned lo,hi; };
    Range ranges[4]{};
    unsigned count{};
    inline static std::uint64_t sent{}, span{}, calls{};
    void mark(unsigned lo,unsigned hi) {
        if(lo>=hi)return;
        unsigned i=0;
        while(i<count && ranges[i].hi+16384u<lo)++i;
        if(i<count && ranges[i].lo<=hi+16384u) {
            auto &r=ranges[i];
            r.lo=std::min(r.lo,lo); r.hi=std::max(r.hi,hi);
            while(i+1<count && ranges[i+1].lo<=r.hi+16384u) {
                r.hi=std::max(r.hi,ranges[i+1].hi);
                for(unsigned j=i+2;j<count;++j)ranges[j-1]=ranges[j];
                --count;
            }
        } else if(count<4) {
            for(unsigned j=count;j>i;--j)ranges[j]=ranges[j-1];
            ranges[i]={lo,hi};++count;
        } else if(!i || (i<count && ranges[i].lo-hi<lo-ranges[i-1].hi)){
            ranges[i].lo=lo;
        } else ranges[i-1].hi=hi;
    }
    template<class F> void submit(F&& f) {
        if(!count)return;
        span+=ranges[count-1].hi-ranges[0].lo;
        for(unsigned i=0;i<count;++i){
            auto r=ranges[i]; f(r.lo,r.hi-r.lo); sent+=r.hi-r.lo; ++calls;
        }
        count=0;
    }
};
}
