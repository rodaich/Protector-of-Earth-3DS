#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
namespace psp::v480 {
template<unsigned Capacity=48,unsigned Descriptors=144> class SlotPool {
public:
 SlotPool()noexcept{owner_.fill(-1);}
 template<class Available> int acquire(unsigned descriptor,Available&& available)noexcept{
  if(descriptor>=Descriptors || !available(descriptor))return -1;
  int chosen=-1;
  for(unsigned i=0;i<Capacity;++i)if(owner_[i]==static_cast<int>(descriptor)){chosen=int(i);break;}
  if(chosen<0){
   for(unsigned i=0;i<Capacity;++i)if(owner_[i]<0){chosen=int(i);break;}
   if(chosen<0)for(unsigned i=0;i<Capacity;++i)if(available(static_cast<unsigned>(owner_[i]))){chosen=int(i);break;}
  }
  if(chosen<0){++exhausted_;return -1;}
  owner_[static_cast<unsigned>(chosen)]=static_cast<int>(descriptor);
  unsigned busy=1;for(unsigned i=0;i<Capacity;++i)if(owner_[i]>=0&&owner_[i]!=static_cast<int>(descriptor)&&!available(static_cast<unsigned>(owner_[i])))++busy;
  peak_=std::max(peak_,busy);++acquired_;return chosen;
 }
 unsigned peak()const noexcept{return peak_;}
 unsigned exhausted()const noexcept{return exhausted_;}
 std::uint64_t acquired()const noexcept{return acquired_;}
 int owner(unsigned slot)const noexcept{return slot<Capacity?owner_[slot]:-1;}
private:
 std::array<int,Capacity> owner_{};
 std::uint64_t acquired_{};
 unsigned peak_{},exhausted_{};
};
}
