#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
namespace psp::v1189 {
inline constexpr unsigned invalid=~0u;
struct PC {std::uint32_t pc{},word{},visits{},changed{},d4{},d8{},d12{},other{},first_next{},different_next{};};
struct Entry {std::uint32_t pc{},word{},calls{},changed{},max_words{};std::uint64_t words{};};
inline std::array<PC,16384> pcs{};
inline std::array<Entry,4096> entries{};
inline bool active{};
inline std::uint64_t decoded{},accepted{},refused{},dispatches{},unpaired{},missing{},markers{},entry_calls{},entry_refused{},orphan{},finalized{};
inline unsigned index_of(std::uint32_t pc,unsigned mask){auto x=pc;x^=x>>16;x*=0x7feb352du;x^=x>>15;return x&mask;}
inline unsigned add_pc(std::uint32_t pc,std::uint32_t w){
 ++decoded;if(pc&3u){++refused;return invalid;}
 auto i=index_of(pc,pcs.size()-1);
 for(unsigned p=0;p<32;++p,i=(i+1)&(pcs.size()-1)){
  auto&r=pcs[i];if(!r.visits){r.pc=pc;r.word=w;r.visits=1;++accepted;return i;}
  if(r.pc==pc){if(r.visits==UINT32_MAX){++refused;return invalid;}++r.visits;if(r.word!=w)++r.changed;++accepted;return i;}
 }
 ++refused;return invalid;
}
inline unsigned add_entry(std::uint32_t pc,std::uint32_t w){
 ++entry_calls;auto i=index_of(pc,entries.size()-1);
 for(unsigned p=0;p<32;++p,i=(i+1)&(entries.size()-1)){
  auto&r=entries[i];if(!r.calls){r.pc=pc;r.word=w;r.calls=1;return i;}
  if(r.pc==pc){++r.calls;if(r.word!=w)++r.changed;return i;}
 }
 ++entry_refused;return invalid;
}
inline void successor(unsigned i,std::uint32_t pc){
 if(i>=pcs.size())return;
 auto&r=pcs[i];auto count=r.d4+r.d8+r.d12+r.other;
 if(!count)r.first_next=pc;else if(pc!=r.first_next)++r.different_next;
 auto delta=pc-r.pc;
 if(delta==4)++r.d4;else if(delta==8)++r.d8;else if(delta==12)++r.d12;else ++r.other;
}
struct Scope {
 unsigned previous=invalid,entry_slot=invalid;std::uint32_t words{};
 bool entry_pending{},dispatch_pending{};
 void finish_entry(){if(entry_pending){++orphan;entry_pending=false;}
  if(entry_slot<entries.size()){auto&r=entries[entry_slot];++finalized;r.words+=words;if(words>r.max_words)r.max_words=words;}
  entry_slot=invalid;words=0;
 }
 void entry(){if(!active)return;finish_entry();previous=invalid;entry_pending=true;++markers;}
 void decode(std::uint32_t pc,std::uint32_t w){
  if(!active)return;
  if(dispatch_pending)++missing;dispatch_pending=true;
  successor(previous,pc);previous=add_pc(pc,w);
  if(entry_pending){entry_pending=false;entry_slot=add_entry(pc,w);words=0;}
  if(entry_slot<entries.size())++words;
 }
 void dispatch(){if(!active)return;if(!dispatch_pending){++unpaired;return;}++dispatches;dispatch_pending=false;}
 ~Scope(){if(dispatch_pending)++missing;finish_entry();}
};
inline void write(FILE*f){
 std::fprintf(f,"PSP_VM_ENTRY_DELTA_V1189\nQ %llu %llu %llu %llu %llu %llu\n",
  (unsigned long long)decoded,(unsigned long long)accepted,(unsigned long long)refused,(unsigned long long)dispatches,(unsigned long long)unpaired,(unsigned long long)missing);
 for(auto&r:pcs)if(r.visits)std::fprintf(f,"K %08x %08x %u %u %u %u %u %u %08x %u\n",r.pc,r.word,r.visits,r.changed,r.d4,r.d8,r.d12,r.other,r.first_next,r.different_next);
 std::fprintf(f,"E %llu %llu %llu %llu %llu\n",(unsigned long long)markers,(unsigned long long)entry_calls,(unsigned long long)entry_refused,(unsigned long long)finalized,(unsigned long long)orphan);
 for(auto&r:entries)if(r.calls)std::fprintf(f,"M %08x %08x %u %u %u %llu\n",r.pc,r.word,r.calls,r.changed,r.max_words,(unsigned long long)r.words);
}
}
