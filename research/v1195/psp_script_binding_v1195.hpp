#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <limits>
namespace psp::v1193 {
using U=std::uint32_t;using Q=std::uint64_t;
// Private builder-generated code-block lookup. Offset is relative to the
// verified original FileInfo image, NOT an inferred guest PC or record ID.
struct Block{U offset{},id{};};
struct HashSlot{U offset{},id{};};
struct Archive{
 U file_info_bytes{},primary_offset{},primary_bytes{};
 const Block* blocks{};U count{};
 const HashSlot* hash{};U hash_capacity{},hash_seed{},max_probe{};
};
struct Lookup{U id{},source_offset{},generation{};bool valid{};};
template<unsigned Pages=8192,unsigned MaxBindings=64> class Registry{
 static_assert(MaxBindings>0&&MaxBindings<65535u);
 static constexpr U guest_base=0x08000000u,page_size=4096u;
 static constexpr U invalid_slot=65535u;
 struct Page{U generation{};std::uint16_t slot{static_cast<std::uint16_t>(invalid_slot)};};
 struct Binding{bool active{};U base{},end{},generation{};Archive archive{};};
 std::array<Page,Pages> pages_{};
 std::array<Binding,MaxBindings> bindings_{};
 U generation_{};
 static U normalize(U address){return address&0x1fffffffu;}
 static bool bounded(U base,U bytes){return bytes&&base>=guest_base&&Q(base)+bytes<=Q(guest_base)+Q(Pages)*page_size;}
 static U hash_key(U off,U seed){U x=(off>>2u)^seed;x^=x>>16u;x*=0x7feb352du;x^=x>>15u;x*=0x846ca68bu;x^=x>>16u;return x;}
 static U block_id(const Archive&a,U off){
  if(a.hash){
   U at=hash_key(off,a.hash_seed)&(a.hash_capacity-1u);
   for(U i=0;i<a.max_probe;++i,at=(at+1u)&(a.hash_capacity-1u)){
    const auto&v=a.hash[at];if(!v.id)return 0u;if(v.offset==off)return v.id;
   }return 0u;
  }
  U lo=0,hi=a.count;while(lo<hi){U mid=lo+(hi-lo)/2u;const auto&b=a.blocks[mid];
   if(off==b.offset)return b.id;if(off<b.offset)hi=mid;else lo=mid+1u;
  }return 0u;
 }
 static bool valid_archive(const Archive&a){
  if(!a.file_info_bytes||!a.primary_bytes||(a.primary_offset&3u)||(a.primary_bytes&3u)||Q(a.primary_offset)+a.primary_bytes>a.file_info_bytes|| (a.count&&!a.blocks))return false;
  if(a.hash && (!a.hash_capacity||(a.hash_capacity&(a.hash_capacity-1u))||a.hash_capacity<a.count||a.max_probe==0u||a.max_probe>8u))return false;
  if(!a.hash&&(a.hash_capacity||a.max_probe))return false;
  for(U i=0;i<a.count;++i){
   const auto&b=a.blocks[i];
   if(!b.id||(b.offset&3u)||b.offset<a.primary_offset||Q(b.offset)+4u>Q(a.primary_offset)+a.primary_bytes||
     (i&&a.blocks[i-1].offset>=b.offset))return false;
   if(a.hash&&block_id(a,b.offset)!=b.id)return false;
  }
  if(a.hash){U present=0;for(U i=0;i<a.hash_capacity;++i)if(a.hash[i].id){
    ++present;const auto&v=a.hash[i];U lo=0,hi=a.count;while(lo<hi){U mid=lo+(hi-lo)/2u;if(a.blocks[mid].offset<v.offset)lo=mid+1u;else hi=mid;}
    if(lo>=a.count||a.blocks[lo].offset!=v.offset||a.blocks[lo].id!=v.id)return false;
   }if(present!=a.count)return false;
  }return true;
 }
 void invalidate(unsigned i){
  auto&v=bindings_[i];if(!v.active)return;
  U first=(v.base-guest_base)/page_size,last=(v.end-1u-guest_base)/page_size;
  for(U n=first;n<=last;++n)if(pages_[n].slot==i&&pages_[n].generation==v.generation)pages_[n]=Page{};
  v.active=false;
 }
 void reset_all(){for(auto&p:pages_)p=Page{};for(auto&b:bindings_)b=Binding{};generation_=0;}
public:
 // Caller must independently authenticate the actual original loaded
 // FileInfo bytes (and retain this static builder block map). Never bind
 // from a filename/prefix alone. Live instruction guards are still
 // mandatory before entering a returned native block.
 bool bind(U guest,U bytes,const Archive&a,bool exact_file_info_identity){
  U base=normalize(guest);
  if(!exact_file_info_identity||bytes!=a.file_info_bytes||!bounded(base,bytes)||!valid_archive(a))return false;
  auto end=base+bytes;
  for(unsigned i=0;i<MaxBindings;++i)if(bindings_[i].active&&base<bindings_[i].end&&bindings_[i].base<end)invalidate(i);
  if(generation_==std::numeric_limits<U>::max())reset_all();
  unsigned slot=MaxBindings;
  for(unsigned i=0;i<MaxBindings;++i)if(!bindings_[i].active){slot=i;break;}
  // No eviction guesses. A full table simply leaves original interpretation.
  if(slot==MaxBindings)return false;
  ++generation_;bindings_[slot]={true,base,end,generation_,a};
  // Only pages which contain compiled entry offsets need a lookup.
  // Other pages fall through without any archive/hash-table access.
  for(U i=0;i<a.count;++i){
   U page=(base+a.blocks[i].offset-guest_base)/page_size;
   pages_[page]={generation_,static_cast<std::uint16_t>(slot)};
  }
  return true;
 }
 // Exact guest free/reuse notifications invalidate overlapping bindings.
 void unbind(U guest,U bytes){
  U base=normalize(guest);
  if(!bounded(base,bytes))return;
  U end=base+bytes;
  for(unsigned i=0;i<MaxBindings;++i)if(bindings_[i].active&&base<bindings_[i].end&&bindings_[i].base<end)invalidate(i);
 }
 Lookup lookup(U guest_pc)const{
  U pc=normalize(guest_pc);
  if((pc&3u)||!bounded(pc,4u))return {};
  const auto&p=pages_[(pc-guest_base)/page_size];
  if(p.slot>=MaxBindings)return {};
  const auto&v=bindings_[p.slot];
  // Page sharing between different adjacent allocations is safe: the
  // newest owner may make an older lookup miss, never authorize it wrong.
  if(!v.active||v.generation!=p.generation||pc<v.base||Q(pc)+4u>v.end)return {};
  U off=pc-v.base;
  const auto&a=v.archive;
  if(off<a.primary_offset||Q(off)+4u>Q(a.primary_offset)+a.primary_bytes)return {};
  U id=block_id(a,off);
  return id?Lookup{id,off,v.generation,true}:Lookup{};
 }
 void clear(){reset_all();}
};
}
