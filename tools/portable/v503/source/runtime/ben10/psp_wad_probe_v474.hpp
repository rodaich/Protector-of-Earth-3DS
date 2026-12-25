#pragma once
#include <cstdint>
#include <algorithm>
namespace psp::v474 {
struct Probe {
    std::uint32_t object{},base{},size{},creations{},requests{},fails{},last_request{},last_free{},min_free{0xFFFFFFFFu},caller{};
    void(*failure_sink)(const Probe&) noexcept=nullptr;
    void construct(std::uint32_t obj,std::uint32_t addr,std::uint32_t bytes) noexcept {
        // Constructor allocation is original. Record only plausible RAM ranges.
        if(obj<0x08800000u || obj>0x09FFFFDCu || addr<0x08800000u || bytes==0 || std::uint64_t(addr)+bytes>0x0A000000u)return;
        object=obj;base=addr;size=bytes;++creations;last_free=bytes;min_free=bytes;
    }
    bool matches(std::uint32_t obj)const noexcept{return creations&&obj==object;}
    void request(std::uint32_t obj,std::uint32_t requested,std::uint32_t lr) noexcept {
        if(!matches(obj))return;++requests;last_request=requested;caller=lr;
    }
    void remaining(std::uint32_t obj,std::uint32_t low,std::uint32_t high)noexcept{
        if(!matches(obj)||low<base||high<low||std::uint64_t(high)>std::uint64_t(base)+size)return;
        last_free=high-low;min_free=std::min(min_free,last_free);
    }
    void fail(std::uint32_t obj,std::uint32_t requested,std::uint32_t available)noexcept{
        if(!matches(obj))return;++fails;last_request=requested;last_free=available;min_free=std::min(min_free,available);
        if(failure_sink)failure_sink(*this);
    }
};
inline Probe wad;
}
