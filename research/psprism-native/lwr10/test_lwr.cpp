#include <cstdint>
#include <iostream>
#include <limits>
std::uint32_t rng_state=0xa6193e7du;std::uint32_t rng(){rng_state^=rng_state<<13;rng_state^=rng_state>>17;rng_state^=rng_state<<5;return rng_state;}
// Compare the exact old GuestMemory LWR expression to ARM mask lowering.
std::uint32_t old(std::uint32_t a,std::uint32_t word,std::uint32_t reg){unsigned shift=(a&3u)*8u;return (reg&(0xFFFFFF00u<<(24u-shift)))|(word>>shift);}
std::uint32_t lowered(std::uint32_t a,std::uint32_t word,std::uint32_t reg){unsigned shift=(a&3u)*8u;return (reg&~(0xffffffffu>>shift))|(word>>shift);}
bool guard(std::uint32_t a){a=(a&0x1fffffffu)&~3u;auto d=0x0a000000u-a-4u;auto rotate=(d>>2)|(d<<30);return (32u<<20)/4u>rotate;}
int main(){constexpr unsigned n=1000000;for(unsigned i=0;i<n;++i){auto a=rng(),word=rng(),reg=rng();if(old(a,word,reg)!=lowered(a,word,reg))return 1;auto c=(a&0x1fffffffu)&~3u;bool expected=c>=0x08000000u&&c<=0x09fffffcu;if(guard(a)!=expected)return 2;}for(auto a:{0x07fffffcu,0x07ffffffu,0x08000000u,0x09ffffffu,0x0a000000u,0x49ffffffu,0xffffffffu})if(guard(a)!=(((a&0x1fffffffu)&~3u)>=0x08000000u&&((a&0x1fffffffu)&~3u)<=0x09fffffcu))return 3;std::cout<<"random_LWR_and_guard_checks="<<n<<" exact=1 original_gameplay_validated=0\n";}
