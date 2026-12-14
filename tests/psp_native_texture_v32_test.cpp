#include "../runtime/ben10/psp_native_tex_v32.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace ben10::v32;
static Key key(unsigned f,unsigned w,unsigned h) {
    return {0x1234ull+f,f,f==3?3u:0u,0,w,h,w,0,0};
}
static std::vector<std::uint32_t> pattern(unsigned w,unsigned h) {
    std::vector<std::uint32_t> r(w*h);
    for(unsigned i=0;i<r.size();++i)r[i]=(i*37u&255u)|((i*71u&255u)<<8)|((i*109u&255u)<<16)|((i*13u&255u)<<24);
    return r;
}
static std::vector<unsigned char> oracle(const Key& k) {
    auto src=pattern(k[4],k[5]); unsigned w=width(k),h=height(k),fmt=format(k),bpp=fmt?2:4;
    std::vector<unsigned char> result(w*h*bpp);
    // Independent inverse address calculation, matching V31 conversion.
    for(unsigned tileY=0;tileY<h/8;++tileY)
    for(unsigned tileX=0;tileX<w/8;++tileX)
    for(unsigned m=0;m<64;++m){
        unsigned x=tileX*8,y=tileY*8;
        for(unsigned i=0;i<3;++i){x|=((m>>(2*i))&1u)<<i;y|=((m>>(2*i+1))&1u)<<i;}
        auto c=src[((h-y-1)%k[5])*k[4]+x%k[4]];
        unsigned r=c&255,g=(c>>8)&255,b=(c>>16)&255,a=c>>24;
        auto q=&result[((tileY*(w/8)+tileX)*64+m)*bpp];
        if(!fmt){q[0]=a;q[1]=b;q[2]=g;q[3]=r;}
        else{
            unsigned v=fmt==3?((r>>3)<<11)|((g>>2)<<5)|(b>>3):fmt==2?((r>>3)<<11)|((g>>3)<<6)|((b>>3)<<1)|(a>>7):((r>>4)<<12)|((g>>4)<<8)|((b>>4)<<4)|(a>>4);
            q[0]=v&255;q[1]=v>>8;
        }
    }
    return result;
}
int main(int argc,char** argv){
    assert(argc==3);
    Store s;
    if(std::strcmp(argv[1],"capture")==0){
        assert(s.capture(argv[2]));
        for(unsigned f=0;f<4;++f){
            auto k=key(f, f==2?2:16, f==3?1:8);
            const unsigned expected_formats[]={3,2,4,0};
            assert(format(k)==expected_formats[f]);
            auto rgba=pattern(k[4],k[5]);
            s.record(k,rgba.data(),rgba.size());
            s.record(k,rgba.data(),rgba.size()); // no duplicate
        }
        s.finish_capture();assert(s.stats.captured==4);return 0;
    }
    if(std::strcmp(argv[1],"invalid")==0){assert(!s.open(argv[2]));return 0;}
    assert(s.open(argv[2])&&s.entries()==4);
    std::uint64_t bytes=0;
    for(unsigned f=0;f<4;++f){
        auto k=key(f,f==2?2:16,f==3?1:8);auto ref=oracle(k);std::vector<unsigned char> got(ref.size());
        if(std::strcmp(argv[1],"corrupt")==0 && f==3){assert(!s.read(k,got.data(),got.size()));assert(s.stats.bad_reads==1);continue;}
        assert(s.read(k,got.data(),got.size())&&got==ref);bytes+=got.size();
        k[0]++;assert(!s.read(k,got.data(),got.size())); // changed source
        k[0]--;k[7]++;assert(!s.read(k,got.data(),got.size())); // changed descriptor
    }
    assert(s.stats.bytes==bytes);
    if(std::strcmp(argv[1],"verify")==0)assert(s.stats.hits==4&&s.stats.misses==8);
    std::cout<<"Native texture exact bytes verified: "<<bytes<<"\n";
}
