#include "psp_memory.hpp"

#include <algorithm>

namespace ben10::allegrex {
namespace {
std::uint32_t physical(std::uint32_t address) {
    // PSP KSEG0/KSEG1 aliases map to the same physical address.
    if ((address & 0xE0000000u) == 0x80000000u ||
        (address & 0xE0000000u) == 0xA0000000u)
        return address & 0x1FFFFFFFu;
    return address;
}
bool range(std::uint32_t address, std::size_t length,
           std::uint32_t base, std::size_t size, std::size_t &offset) {
    if (address < base) return false;
    const std::uint64_t delta = static_cast<std::uint64_t>(address) - base;
    if (delta > size || length > size - static_cast<std::size_t>(delta)) return false;
    offset = static_cast<std::size_t>(delta);
    return true;
}
bool bus_r8(void *p,std::uint32_t a,std::uint8_t *v){return v&&static_cast<PspMemory*>(p)->read8(a,*v);}
bool bus_r16(void *p,std::uint32_t a,std::uint16_t *v){return v&&static_cast<PspMemory*>(p)->read16(a,*v);}
bool bus_r32(void *p,std::uint32_t a,std::uint32_t *v){return v&&static_cast<PspMemory*>(p)->read32(a,*v);}
bool bus_w8(void *p,std::uint32_t a,std::uint8_t v){return static_cast<PspMemory*>(p)->write8(a,v);}
bool bus_w16(void *p,std::uint32_t a,std::uint16_t v){return static_cast<PspMemory*>(p)->write16(a,v);}
bool bus_w32(void *p,std::uint32_t a,std::uint32_t v){return static_cast<PspMemory*>(p)->write32(a,v);}
}
PspMemory::PspMemory() : ram_(kRamSize), vram_(kVramSize), scratch_(kScratchSize) {}
bool PspMemory::locate(std::uint32_t a,std::size_t n,Region &r,std::size_t &o) {
    a=physical(a);
    if(range(a,n,kRamBase,ram_.size(),o)){r={ram_.data(),ram_.size(),kRamBase};return true;}
    if(range(a,n,kVramBase,vram_.size(),o)){r={vram_.data(),vram_.size(),kVramBase};return true;}
    if(range(a,n,kScratchBase,scratch_.size(),o)){r={scratch_.data(),scratch_.size(),kScratchBase};return true;}
    return false;
}
bool PspMemory::locate(std::uint32_t a,std::size_t n,const Region &r,std::size_t &o) const {
    return range(physical(a),n,r.base,r.size,o);
}
bool PspMemory::contains(std::uint32_t a,std::size_t n) const {
    Region r{}; std::size_t o=0; return const_cast<PspMemory*>(this)->locate(a,n,r,o);
}
bool PspMemory::read8(std::uint32_t a,std::uint8_t &v) const {
    Region r{};std::size_t o=0;if(!const_cast<PspMemory*>(this)->locate(a,1,r,o))return false;v=r.data[o];return true;
}
bool PspMemory::read16(std::uint32_t a,std::uint16_t &v) const {
    std::uint8_t x,y;if((a&1u)||!read8(a,x)||!read8(a+1u,y))return false;v=static_cast<std::uint16_t>(x|(static_cast<std::uint16_t>(y)<<8));return true;
}
bool PspMemory::read32(std::uint32_t a,std::uint32_t &v) const {
    std::uint16_t x,y;if((a&3u)||!read16(a,x)||!read16(a+2u,y))return false;v=static_cast<std::uint32_t>(x)|(static_cast<std::uint32_t>(y)<<16);return true;
}
bool PspMemory::write8(std::uint32_t a,std::uint8_t v) {
    Region r{};std::size_t o=0;if(!locate(a,1,r,o))return false;r.data[o]=v;return true;
}
bool PspMemory::write16(std::uint32_t a,std::uint16_t v) {
    if(a&1u)return false;return write8(a,static_cast<std::uint8_t>(v))&&write8(a+1u,static_cast<std::uint8_t>(v>>8));
}
bool PspMemory::write32(std::uint32_t a,std::uint32_t v) {
    if(a&3u)return false;return write16(a,static_cast<std::uint16_t>(v))&&write16(a+2u,static_cast<std::uint16_t>(v>>16));
}
bool PspMemory::write_block(std::uint32_t a,const std::uint8_t *data,std::size_t n) {
    if ((n && !data) || !contains(a,n)) return false;
    if (!n) return true;
    Region r{}; std::size_t o=0;
    if (!locate(a,n,r,o)) return false;
    std::copy(data,data+n,r.data+o);
    return true;
}
bool PspMemory::zero(std::uint32_t a,std::size_t n) {
    if (!contains(a,n)) return false;
    if (!n) return true;
    Region r{}; std::size_t o=0;
    if (!locate(a,n,r,o)) return false;
    std::fill(r.data+o,r.data+o+n,0);
    return true;
}
Bus PspMemory::make_bus(PspMemory &m) {
    Bus b{};b.user=&m;b.read8=bus_r8;b.read16=bus_r16;b.read32=bus_r32;
    b.write8=bus_w8;b.write16=bus_w16;b.write32=bus_w32;return b;
}
} // namespace ben10::allegrex
