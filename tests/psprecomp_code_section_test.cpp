#include "psprecomp/elf32.hpp"
#include "psprecomp/program_analysis.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void put16(std::vector<std::uint8_t> &b, std::size_t o, std::uint16_t v) {
    b[o] = static_cast<std::uint8_t>(v); b[o + 1] = static_cast<std::uint8_t>(v >> 8u);
}
void put32(std::vector<std::uint8_t> &b, std::size_t o, std::uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) b[o + i] = static_cast<std::uint8_t>(v >> (i * 8u));
}
std::vector<std::uint8_t> make_elf(bool with_sections) {
    constexpr std::size_t phoff = 52, dataoff = 0x100, stroff = 0x120, shoff = 0x140;
    const std::string names("\0.shstrtab\0.text\0.rodata\0", 25);
    std::vector<std::uint8_t> b(with_sections ? shoff + 4 * 40 : dataoff + 0x20, 0);
    b[0]=0x7f; b[1]='E'; b[2]='L'; b[3]='F'; b[4]=1; b[5]=1; b[6]=1;
    put16(b,16,2); put16(b,18,8); put32(b,20,1); put32(b,24,0x08804000);
    put32(b,28,phoff); put16(b,40,52); put16(b,42,32); put16(b,44,1);
    put32(b,phoff,1); put32(b,phoff+4,dataoff); put32(b,phoff+8,0x08804000);
    put32(b,phoff+12,0x08804000); put32(b,phoff+16,0x20); put32(b,phoff+20,0x20);
    put32(b,phoff+24,5); put32(b,phoff+28,16);
    // The last half of this executable PT_LOAD is deliberately data-like.
    for (std::size_t i=0;i<8;i++) put32(b,dataoff+i*4,0x24020000u+static_cast<std::uint32_t>(i));
    if (!with_sections) return b;
    std::copy(names.begin(), names.end(), b.begin()+stroff);
    put32(b,32,shoff); put16(b,46,40); put16(b,48,4); put16(b,50,1);
    auto sh=[&](std::size_t n,std::uint32_t name,std::uint32_t type,std::uint32_t flags,
                std::uint32_t addr,std::uint32_t off,std::uint32_t size) {
        const auto p=shoff+n*40; put32(b,p,name); put32(b,p+4,type); put32(b,p+8,flags);
        put32(b,p+12,addr); put32(b,p+16,off); put32(b,p+20,size); put32(b,p+32,4);
    };
    sh(1,1,3,0,0,stroff,static_cast<std::uint32_t>(names.size()));
    sh(2,11,1,0x6,0x08804000,dataoff,0x10); // .text: SHF_ALLOC|SHF_EXECINSTR
    sh(3,17,1,0x2,0x08804010,dataoff+0x10,0x10); // .rodata: allocated, not executable
    return b;
}
}
int main() {
    try {
        auto elf=psprecomp::Elf32Image::from_bytes(make_elf(true),"section-boundary.elf");
        const auto ranges=psprecomp::executable_ranges(elf,0x08804000);
        if(ranges.size()!=1 || ranges[0].start!=0x08804000 || ranges[0].end!=0x08804010)
            throw std::runtime_error("SHF_EXECINSTR filtering did not exclude embedded .rodata");
        auto stripped=psprecomp::Elf32Image::from_bytes(make_elf(false),"stripped-fallback.elf");
        const auto fallback=psprecomp::executable_ranges(stripped,0x08804000);
        if(fallback.size()!=1 || fallback[0].start!=0x08804000 || fallback[0].end!=0x08804020)
            throw std::runtime_error("stripped ELF PT_LOAD fallback changed unexpectedly");
        std::cout << "PSPRecomp code/data section boundary tests passed\n";
        return 0;
    } catch(const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
