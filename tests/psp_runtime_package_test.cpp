#include "psp_machine.hpp"
#include <cassert>
#include <cstdint>
#include <vector>

using namespace ben10::allegrex;
static void put16(std::vector<std::uint8_t>&b,std::size_t o,std::uint16_t v){
 b[o]=static_cast<std::uint8_t>(v);b[o+1]=static_cast<std::uint8_t>(v>>8);
}
static void put32(std::vector<std::uint8_t>&b,std::size_t o,std::uint32_t v){
 for(unsigned i=0;i<4;++i)b[o+i]=static_cast<std::uint8_t>(v>>(i*8));
}
int main(){
 // B10P v1, two PT_LOAD descriptors; executable segment + GP/data segment.
 std::vector<std::uint8_t> pkg(20+40+8+4,0);
 pkg[0]='B';pkg[1]='1';pkg[2]='0';pkg[3]='P';
 put16(pkg,4,1);put16(pkg,6,2);
 put32(pkg,8,0x08804000);put32(pkg,12,0x08805000);put32(pkg,16,20);
 // executable PT_LOAD: 4 bytes of code, 8 bytes mapped memory
 put32(pkg,20,0x08804000);put32(pkg,24,4);put32(pkg,28,8);put32(pkg,32,1);put32(pkg,36,60);
 // data PT_LOAD: GP points to this segment
 put32(pkg,40,0x08805000);put32(pkg,44,4);put32(pkg,48,4);put32(pkg,52,0);put32(pkg,56,64);
 // addiu v0,zero,42 ; data marker
 put32(pkg,60,0x2402002A);put32(pkg,64,0x12345678);
 PspMachine machine;
 assert(machine.load_module_package(pkg.data(),pkg.size(),0x08806000));
 assert(machine.cpu().pc==0x08804000);
 assert(machine.cpu().gpr[28]==0x08805000);
 assert(machine.cpu().gpr[29]==0x08806000);
 assert(machine.step()==Fault::None && machine.cpu().gpr[2]==42);
 std::uint32_t marker=0;assert(machine.memory().read32(0x08805000,marker)&&marker==0x12345678);
 std::uint32_t bss=1;assert(machine.memory().read32(0x08804004,bss)&&bss==0);

 auto bad=pkg;bad[0]='X';PspMachine invalid;assert(!invalid.load_module_package(bad.data(),bad.size(),0x08806000));
 bad=pkg;put32(bad,36,0xFFFFFFFC);PspMachine out_of_range;assert(!out_of_range.load_module_package(bad.data(),bad.size(),0x08806000));
 bad=pkg;put16(bad,4,2);PspMachine wrong_version;assert(!wrong_version.load_module_package(bad.data(),bad.size(),0x08806000));
 bad=pkg;put32(bad,44,0xFFFFFFFC);PspMachine invalid_segment;assert(!invalid_segment.load_module_package(bad.data(),bad.size(),0x08806000));
 std::uint32_t untouched=1;assert(invalid_segment.memory().read32(0x08804000,untouched)&&untouched==0);
 return 0;
}
