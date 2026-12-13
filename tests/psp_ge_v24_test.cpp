#include "../runtime/ben10/psp_ge_v24.hpp"
#include <string_view>
#include <cassert>
int main() {
    ben10::v24::HotPc p;
    p.note(0x08800000);assert(p.slots[0].hits==0);
    p.enabled=true;
    p.note(0x08800000);p.note(0x88800000);p.note(0x08800001);p.note(0x04000000);
    unsigned total=0;for(auto &slot:p.slots)total+=slot.hits;
    assert(total==2 && p.dropped==0);
    for(auto &slot:p.slots)if(slot.hits)slot.hits=0xffffffffu;
    p.note(0x08800000);for(auto &slot:p.slots)if(slot.hits)assert(slot.hits==0xffffffffu);
    auto f=std::tmpfile();assert(f);p.write(f,"test");std::rewind(f);
    char buf[64];assert(std::fgets(buf,sizeof(buf),f));assert(std::string_view(buf)=="PSP_HOT_PC_V24\n");std::fclose(f);
}
