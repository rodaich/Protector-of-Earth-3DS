#include "psprecomp/allegrex_context.hpp"
#include <cassert>
#include <bit>
using psprecomp::AllegrexContext;
template<unsigned R,unsigned N> void verify(){
    for(unsigned prefix:{0u,1u,3u,0x100u,0xF00u,0x555u}){
        AllegrexContext a,b;
        for(unsigned i=0;i<128;++i)a.vfpu[i]=float(i)-64.f;
        b=a;
        a.vfpu_ctrl[2]=b.vfpu_ctrl[2]=prefix;
        const float source[4]={-0.0f,2.5f,-4.f,0.25f};
        a.write_vfpu_vector_with_destination_prefix_ct<R,N>(source);
        b.write_vfpu_vector_with_destination_prefix(source,R,N);
        for(unsigned i=0;i<128;++i)
            assert(std::bit_cast<unsigned>(a.vfpu[i])==std::bit_cast<unsigned>(b.vfpu[i]));
        assert(a.vfpu_ctrl==b.vfpu_ctrl);
    }
}
int main(){verify<0,1>();verify<32,2>();verify<65,3>();verify<17,4>();}
