#pragma once
#include "psp_script_binding_v1195.hpp"
#include <array>
#include <cstdint>
#include <limits>
namespace psp::v1206 {
using U=std::uint32_t;using Q=std::uint64_t;using Lookup=psp::v1193::Lookup;using Archive=psp::v1193::Archive;
// Bounded sparse guest pages, dense 16-bit native entry IDs within each
// allocated page. No allocation, hashing or probing on a hot lookup.
template<unsigned Pages=8192,unsigned MaxBindings=64,unsigned PoolPages=64>
class DenseRegistry{
 static_assert(Pages>0&&Pages<=32768&&MaxBindings>0&&MaxBindings<65535&&PoolPages>0&&PoolPages<65535);
 static constexpr U guest_base=0x08000000u,page_size=4096u,invalid=65535u;
 struct Binding{bool active{};U base{},end{},generation{};};
 struct Page{std::uint16_t owner{static_cast<std::uint16_t>(invalid)};U index{},generation{};std::array<std::uint16_t,1024> ids{};};
 std::array<std::uint16_t,Pages> page_slots_{};
 std::array<Binding,MaxBindings> bindings_{};
 std::array<Page,PoolPages> pool_{};
 U generation_{};
 static U normalize(U a){return a&0x1fffffffu;}
 static bool bounded(U base,U bytes){return bytes&&base>=guest_base&&Q(base)+bytes<=Q(guest_base)+Q(Pages)*page_size;}
 static bool valid(const Archive&a){
  if(!a.file_info_bytes||!a.primary_bytes||(a.primary_offset&3u)||(a.primary_bytes&3u)||Q(a.primary_offset)+a.primary_bytes>a.file_info_bytes||!a.count||!a.blocks)return false;
  for(U i=0;i<a.count;++i){const auto&b=a.blocks[i];
   if(!b.id||b.id>=invalid||(b.offset&3u)||b.offset<a.primary_offset||Q(b.offset)+4u>Q(a.primary_offset)+a.primary_bytes||(i&&a.blocks[i-1].offset>=b.offset))return false;
  }return true;
 }
 void free_page(unsigned p){
  auto&v=pool_[p];if(v.owner==invalid)return;
  if(v.index<Pages&&page_slots_[v.index]==p)page_slots_[v.index]=static_cast<std::uint16_t>(invalid);
  v.owner=static_cast<std::uint16_t>(invalid);v.generation=0;
  if(stats.resident_pages) --stats.resident_pages;
 }
 void invalidate(unsigned i){
  auto&b=bindings_[i];if(!b.active)return;
  for(unsigned p=0;p<PoolPages;++p)if(pool_[p].owner==i&&pool_[p].generation==b.generation)free_page(p);
  b.active=false;
 }
 void reset(){
  page_slots_.fill(static_cast<std::uint16_t>(invalid));
  for(auto&b:bindings_)b=Binding{};
  for(auto&p:pool_){p.owner=static_cast<std::uint16_t>(invalid);p.generation=0;}
  generation_=0;stats.resident_pages=0;
 }
public:
 struct Stats{U resident_pages{},peak_pages{},pool_refused{},shared_page_replaced{};};
 Stats stats{};
 DenseRegistry(){reset();}
 void clear(){reset();}
 bool bind(U guest,U bytes,const Archive&a,bool exact){
  U base=normalize(guest);
  if(!exact||bytes!=a.file_info_bytes||(base&3u)||!bounded(base,bytes)||!valid(a))return false;
  U end=base+bytes;
  for(unsigned i=0;i<MaxBindings;++i)if(bindings_[i].active&&base<bindings_[i].end&&bindings_[i].base<end)invalidate(i);
  if(generation_==std::numeric_limits<U>::max())reset();
  unsigned owner=MaxBindings;
  for(unsigned i=0;i<MaxBindings;++i)if(!bindings_[i].active){owner=i;break;}
  if(owner==MaxBindings)return false;
  ++generation_;bindings_[owner]={true,base,end,generation_};
  U previous=~0u;unsigned slot=PoolPages;
  for(U i=0;i<a.count;++i){
   U pc=base+a.blocks[i].offset;U page=(pc-guest_base)/page_size;
   if(page!=previous){
    previous=page;slot=PoolPages;
    auto old=page_slots_[page];
    if(old<PoolPages){free_page(old);++stats.shared_page_replaced;}
    for(unsigned j=0;j<PoolPages;++j)if(pool_[j].owner==invalid){slot=j;break;}
    if(slot==PoolPages){++stats.pool_refused;continue;}
    auto&v=pool_[slot];v.owner=static_cast<std::uint16_t>(owner);v.index=page;v.generation=generation_;v.ids.fill(0);
    page_slots_[page]=static_cast<std::uint16_t>(slot);++stats.resident_pages;
    if(stats.resident_pages>stats.peak_pages)stats.peak_pages=stats.resident_pages;
   }
   if(slot<PoolPages)pool_[slot].ids[(pc&(page_size-1u))>>2u]=static_cast<std::uint16_t>(a.blocks[i].id);
  }
  return true;
 }
 void unbind(U guest,U bytes){
  U base=normalize(guest);if(!bounded(base,bytes))return;U end=base+bytes;
  for(unsigned i=0;i<MaxBindings;++i)if(bindings_[i].active&&base<bindings_[i].end&&bindings_[i].base<end)invalidate(i);
 }
 __attribute__((always_inline)) Lookup lookup(U guest)const{
  U pc=normalize(guest);U off=pc-guest_base;
  if((pc&3u)||off>=Pages*page_size)return {};
  auto slot=page_slots_[off>>12u];if(slot>=PoolPages)return {};
  const auto&v=pool_[slot];auto id=v.ids[(pc&4095u)>>2u];if(!id||v.owner>=MaxBindings)return {};
  const auto&b=bindings_[v.owner];if(!b.active||b.generation!=v.generation||pc<b.base||pc>=b.end)return {};
  return {id,pc-b.base,b.generation,true};
 }
};
}
