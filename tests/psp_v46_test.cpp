#include "../runtime/ben10/psp_hot_v41.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace psp::v41;
int main(){
 std::mt19937 rng(73);
 auto decode=[](uint32_t arg){float v;arg<<=8;std::memcpy(&v,&arg,4);return v;};
 for(unsigned op:{43u,59u,61u,63u,65u})for(unsigned n=0;n<4000;++n){
    uint32_t words[32];unsigned stop=rng()%33;
    for(unsigned j=0;j<32;++j)words[j]=((j==stop?4u:op)<<24)|(rng()&0xffffffu);
    unsigned len=op==43?96:op==63?16:12;
    float a[96]{},b[96]{};unsigned i=rng()%(len+2),k=i;
    unsigned budget=rng()%40,stall=rng()%33;
    unsigned lim=matrix_window(4096,4096+4*stall,budget);
    assert(lim==std::min(stall,budget));
    uint32_t last=0,expected=0,v=0,w=0;
    auto used=matrix_run(reinterpret_cast<const uint8_t*>(words),lim,op,a,len,i,v,last,decode);
    for(unsigned j=0;j<std::min(stop,lim);++j){
        expected=words[j]&0xffffffu;
        if(k<len){float x=decode(expected);if(std::memcmp(&b[k],&x,4))++w;b[k]=x;}++k;
    }
    assert(used==std::min(stop,lim)&&i==k&&last==expected&&v==w&&!std::memcmp(a,b,sizeof a));
 }
 assert(matrix_window(0xfffffffc,0,100)==0);
 assert(matrix_window(4096,0,100)==32);
 std::cout<<"20000 matrix cases passed\n";
}
