#include "psp_geometry_origin_v1131.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
int main(int argc,char**argv){assert(argc==2);psp::v1131::Capture c;c.armed.store(true);c.frame.store(12960);std::array<std::uint8_t,128> v{};std::array<std::uint8_t,32> i{};for(unsigned j=0;j<v.size();j++)v[j]=j;for(unsigned j=0;j<i.size();j++)i[j]=j+7;psp::v1131::Shape s{0,16,8,16,3,0,2,0,1};for(int j=0;j<100;j++)c.observe(s,v.data(),v.size(),i.data(),i.size());v[9]^=1;c.observe(s,v.data(),v.size(),i.data(),i.size());c.observe(s,nullptr,0,i.data(),i.size());c.frame.store(14160);c.observe(s,v.data(),v.size(),i.data(),i.size());assert(c.dump(argv[1]));std::puts("exact bounded dedup capture written");}
