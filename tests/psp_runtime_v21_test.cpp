#include "../runtime/ben10/psp_runtime_v21.hpp"
#include <array>
#include <cassert>
#include <cstdio>
struct Memory {
    bool contains(unsigned a,unsigned n) const {return a>=0x1000 && a<=0x1100 && n<=0x1100-a;}
};
int main(){
    using namespace ben10::v21;
    std::array<unsigned,32> r{};
    r[8]=0x1020;r[29]=0xdeadbeef;
    assert(atrac_remain_address(r)==0x1020);
    Memory m;
    assert(valid_word_output(m,0));assert(valid_word_output(m,0x1020));
    assert(!valid_word_output(m,0x1021));assert(!valid_word_output(m,0x1100));
    assert(!valid_word_output(m,0xffffffff));
    GuestLogBudget log;
    for(int i=0;i<1024;++i)log.allow();
    assert(log.calls==1024 && log.displayed==15 && log.suppressed==1009);
    std::puts("V21 PSP EABI arguments, pointer checks and bounded logging PASS");
}
