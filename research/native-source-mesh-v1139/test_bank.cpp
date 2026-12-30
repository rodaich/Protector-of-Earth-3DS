#include "psp_source_mesh_bank_v1132.hpp"
#include "psp_raw_vertex_v491.hpp"
#include <fstream>
#include <iterator>
#include <cassert>
#include <vector>
#include <string>
struct L{unsigned uv_format=2,color_format=7,normal_format=0,pos_format=3,weight_format=0,index_format=2,weights=0,morphs=1,size=20,weight_offset=0,uv_offset=0,color_offset=4,normal_offset=8,pos_offset=8;bool through=false;};
int main(int argc,char**argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t>d{std::istreambuf_iterator<char>(f),{}};assert(d.size()==320);const unsigned off=80+64+3*20;auto raw=d.data()+off;auto idx=raw+80;psp::v1132::Bank b;const std::string sha(64,'0');assert(b.load(argv[1],sha));b.mode=1;psp::v1132::Key k{2u|(7u<<2)|(3u<<7)|(2u<<11),20,4,9,3,5,2,0};auto*x=b.lookup(k,raw,80,idx,18);assert(x&&b.plan_equal(*x,psp::v491::plan(L{})));b.audit(true);uint16_t expected[]{0,1,2,2,1,3,0,2,3};for(unsigned j=0;j<9;j++)assert(b.triangle(*x,j)==expected[j]);b.mode=2;std::vector<uint16_t>out;assert(b.emit(*x,100,[&](uint16_t a,uint16_t c,uint16_t z){out.insert(out.end(),{a,c,z});}));for(unsigned j=0;j<9;j++)assert(out[j]==expected[j]+100);raw[0]^=1;assert(!b.lookup(k,raw,80,idx,18));raw[0]^=1;
 d.back()^=1;std::string corrupt=std::string(argv[1])+".corrupt";std::ofstream g(corrupt,std::ios::binary);g.write(reinterpret_cast<char*>(d.data()),d.size());g.close();psp::v1132::Bank bad;assert(!bad.load(corrupt.c_str(),sha));std::puts("loader rejects corrupted indices; native plan, triangle list, exact byte guard and base rebasing passed");}
