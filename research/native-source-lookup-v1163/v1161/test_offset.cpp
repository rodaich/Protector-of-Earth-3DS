#include "psp_atlas_offset_index_v1161.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
struct Entry{unsigned key{},offset{},n{},source{};};
int main(){
 std::mt19937 rng(314159);
 unsigned long trials=0;
 for(unsigned k=0;k<500;k++){
  std::vector<Entry> entries;
  for(unsigned i=0,m=rng()%769;i<m;i++)entries.push_back({unsigned(rng()%40),unsigned(rng()%100),unsigned(rng()%8),unsigned(rng()%5)});
  std::stable_sort(entries.begin(),entries.end(),[](auto a,auto b){return a.key<b.key;});
  psp::v1161::OffsetIndex<> idx;auto off=[&](auto i){return entries[i].offset;};assert(idx.build(entries.size(),off));
  for(unsigned t=0;t<500;t++){
   const unsigned key=rng()%44,offset=rng()%105,n=rng()%9;
   auto match=[&](unsigned j){const auto&e=entries[j];return e.key==key&&e.n==n&&e.source!=0;};
   unsigned old=~0u;
   for(unsigned j=0;j<entries.size();j++)if(entries[j].offset==offset&&match(j)){old=j;break;}
   assert(old==idx.find(offset,off,match));++trials;
  }
 }
 psp::v1161::OffsetIndex<> idx;assert(!idx.build(769,[](auto a){return a;}));
 assert(idx.find(0,[](auto a){return a;},[](auto){return true;})==~0u);
 std::printf("PASS %lu exact offset/key/length comparisons\n",trials);
}
