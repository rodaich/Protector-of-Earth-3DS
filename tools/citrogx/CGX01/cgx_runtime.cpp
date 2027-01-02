#include <3ds.h>
#include "cgx_bridge.hpp"
#include "cgx_runtime.hpp"
#include <cstring>
namespace cgx01 {
static unsigned selected;
static Stats report{};
void configure(unsigned mode){ selected=mode; }
Stats stats(){ return report; }
}
extern "C" void __real_GPUCMD_Add(u32, const u32*,u32);
extern "C" void __wrap_GPUCMD_Add(u32 header,const u32* param,u32 count){
    // libctru's command buffer is already single-owner; never introduce a new
    // producer. Selection is immutable while the existing worker runs.
    if(cgx01::selected==2){
        if(cgx01::emit(gpuCmdBuf,gpuCmdBufSize,gpuCmdBufOffset,header,param,count))return;
    } else if(cgx01::selected==1){
        // Audit is strictly observational: preserve real GPUCMD_Add as authority.
        u32* base=gpuCmdBuf;const u32 start=gpuCmdBufOffset, cap=gpuCmdBufSize;
        u32 expected[258];u32 local=0;
        // The same actual admission rules, including the original buffer's space
        // and source aliasing, must apply before comparing an independent packet.
        const u32 words=count<=256 ? count+1u+((count&1u)==0u):0u;
        const auto a=reinterpret_cast<std::uintptr_t>(param);
        const auto b=base&&start<=cap?reinterpret_cast<std::uintptr_t>(base+start):0;
        const bool alias=count>1&&words&&(a<=b?b-a<std::uintptr_t(count)*4:a-b<std::uintptr_t(words)*4);
        const bool admitted=base&&start<=cap&&!(start&1)&&words<=cap-start&&!alias&&cgx01::emit(expected,258,local,header,param,count);
        __real_GPUCMD_Add(header,param,count);
        if(admitted){
            ++cgx01::report.admitted;
            if(gpuCmdBuf!=base||gpuCmdBufOffset!=start+local||std::memcmp(base+start,expected,local*4u)!=0)++cgx01::report.failed;
        }else ++cgx01::report.refused;
        return;
    }
    __real_GPUCMD_Add(header,param,count);
}
