#pragma once
#include <cstdint>
namespace psp::v53 {
inline unsigned addresses{},draws{};
inline unsigned emit(std::uint16_t* out,unsigned base,unsigned n,bool strip,bool fan){
    if(n<3)return 0;
    if(!strip&&!fan){
        const unsigned size=n-n%3;
        for(unsigned i=0;i<size;++i)out[i]=base+i;
        return size;
    }
    if(fan){
        for(unsigned i=1;i+1<n;++i){
            *out++=base;*out++=base+i;*out++=base+i+1;
        }
    }else{
        unsigned i=0;
        for(;i+3<n;i+=2){
            unsigned a=base+i;
            out[0]=a;out[1]=a+1;out[2]=a+2;
            out[3]=a+2;out[4]=a+1;out[5]=a+3;
            out+=6;
        }
        if(i+2<n){out[0]=base+i;out[1]=base+i+1;out[2]=base+i+2;}
    }
    return (n-2)*3;
}
}
