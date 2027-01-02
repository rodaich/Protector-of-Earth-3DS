#pragma once
// Exact shared State transfer. No original game-code or assets.
#include <bit>
#include <cstdint>
#include <cstring>
#include <utility>
#include "wire.hpp"
namespace prism09 {
template<class State,class Context,std::size_t...I>
inline void copy_vfpu_to(State&s,const Context&c,std::index_sequence<I...>){((s.vfpu[I]=std::bit_cast<std::uint32_t>(c.vfpu[prism02::context_index(I)])),...);}
template<class State,class Context,std::size_t...I>
inline void copy_vfpu_back(Context&c,const State&s,std::index_sequence<I...>){((c.vfpu[prism02::context_index(I)]=std::bit_cast<float>(s.vfpu[I])),...);}
template<class State,class Context>inline void copy_to(State&s,const Context&c){
 static_assert(sizeof(s.gpr)==sizeof(c.gpr));static_assert(sizeof(s.fpr)==sizeof(c.fpr));static_assert(sizeof(s.vfpu_ctrl)==sizeof(c.vfpu_ctrl));static_assert(sizeof(s.vfpu)==sizeof(c.vfpu));
 std::memcpy(s.gpr,c.gpr.data(),sizeof(s.gpr));std::memcpy(s.fpr,c.fpr.data(),sizeof(s.fpr));std::memcpy(s.vfpu_ctrl,c.vfpu_ctrl.data(),sizeof(s.vfpu_ctrl));
 copy_vfpu_to(s,c,std::make_index_sequence<128>{});s.hi=c.hi;s.lo=c.lo;s.pc=c.pc;s.fcr31=c.fcr31;
}
template<class State,class Context>inline void copy_back(Context&c,const State&s){
 std::memcpy(c.gpr.data(),s.gpr,sizeof(s.gpr));std::memcpy(c.fpr.data(),s.fpr,sizeof(s.fpr));std::memcpy(c.vfpu_ctrl.data(),s.vfpu_ctrl,sizeof(s.vfpu_ctrl));
 copy_vfpu_back(c,s,std::make_index_sequence<128>{});c.hi=s.hi;c.lo=s.lo;c.pc=s.pc;c.fcr31=s.fcr31;
}
}
