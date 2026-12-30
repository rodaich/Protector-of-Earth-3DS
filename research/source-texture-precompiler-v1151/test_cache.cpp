#include "psp_texture_immutable_cache_v1148.hpp"
#include <cassert>
#include <vector>
int main(){
 psp::v1148::Cache c;assert(c.init(1024*1024));std::vector<uint8_t> v(65536);for(unsigned i=0;i<v.size();++i)v[i]=i*17;
 psp::v1148::Key k{};k[0]=12;auto a=0x08810000u;
 c.observe(k,a,v.data(),v.size(),1);assert(!c.candidate(a,v.size()));c.observe(k,a,v.data(),v.size(),2);auto*p=c.candidate(a,v.size());assert(p&&!memcmp(p,v.data(),v.size()));assert(c.token(p,v.size()));v[1]^=7;assert(memcmp(p,v.data(),v.size()));assert(c.candidate(a+1,v.size()-1)==p+1);
 auto b=a+0x100000u;c.observe(k,b,v.data(),v.size(),3);assert(!c.candidate(a,v.size()));assert(c.candidate(b,v.size())==p);
 for(unsigned i=1;i<50;++i){k[0]=i+100;c.observe(k,b+0x20000u*i,v.data(),v.size(),2);}
 assert(c.stats().used<=c.stats().capacity&&c.stats().refused>0);assert(c.candidate(b,v.size())==p);assert(c.token(p,v.size()));assert(!c.token(v.data(),v.size()));c.report(stdout);
}
