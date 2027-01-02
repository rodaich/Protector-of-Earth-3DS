#include <3ds.h>
#include <citro3d.h>
#include <cstddef>
#include <cstring>
extern "C" {
#include "vendor/citro3d_internal.h"
}
#include "cgx_draw_packet.hpp"
#include "cgx_draw_runtime.hpp"
// Checked against the actual devkitPro citro3d 1.7.1 lib's disassembly and
// matching official internal header. CMake must pin this archive's SHA-256.
static_assert(offsetof(C3D_Context,flags)==0x20);
static_assert(offsetof(C3D_Context,bufInfo)+offsetof(C3D_BufInfo,base_paddr)==0x40);
static_assert(C3DiF_DrawUsed==2);
namespace cgx02 {
static unsigned selected;
static Stats report{};
void configure(unsigned mode){selected=mode;}
Stats stats(){return report;}
// After C3Di_UpdateContext, preserve original fallback on insufficient space.
// GPUCMD_Add handles the legacy overflow behavior; no direct partial writes.
static void emit_packets(const u32* words,unsigned count){
 if(gpuCmdBuf&&gpuCmdBufOffset<=gpuCmdBufSize&&count<=gpuCmdBufSize-gpuCmdBufOffset){
   std::memcpy(gpuCmdBuf+gpuCmdBufOffset,words,count*4u);gpuCmdBufOffset+=count;
 }else{for(unsigned i=0;i<count;i+=2)GPUCMD_Add(words[i+1],words+i,1);}
}
static bool exact_tail(const u32* expected,unsigned count){
 return gpuCmdBuf&&gpuCmdBufOffset>=count&&gpuCmdBufOffset<=gpuCmdBufSize&&
        std::memcmp(gpuCmdBuf+gpuCmdBufOffset-count,expected,count*4u)==0&&
        (C3Di_GetContext()->flags&C3DiF_DrawUsed)!=0;
}
}
extern "C" void __real_C3D_DrawArrays(GPU_Primitive_t,int,int);
extern "C" void __real_C3D_DrawElements(GPU_Primitive_t,int,int,const void*);
extern "C" void __wrap_C3D_DrawArrays(GPU_Primitive_t prim,int first,int count){
 if(!cgx02::selected){__real_C3D_DrawArrays(prim,first,count);return;}
 if(cgx02::selected==1){
   u32 packet[cgx02::arrays_words];citrogx::Words w(packet,packet+cgx02::arrays_words);
   cgx02::arrays(w,prim,u32(first),u32(count));__real_C3D_DrawArrays(prim,first,count);
   ++cgx02::report.arrays;if(!cgx02::exact_tail(packet,cgx02::arrays_words))++cgx02::report.failed;return;
 }
 C3Di_UpdateContext();
 if(gpuCmdBuf&&gpuCmdBufOffset<=gpuCmdBufSize&&cgx02::arrays_words<=gpuCmdBufSize-gpuCmdBufOffset){
    citrogx::Words w(gpuCmdBuf+gpuCmdBufOffset,gpuCmdBuf+gpuCmdBufSize);cgx02::arrays(w,prim,u32(first),u32(count));gpuCmdBufOffset+=cgx02::arrays_words;
 }else{u32 packet[cgx02::arrays_words];citrogx::Words w(packet,packet+cgx02::arrays_words);cgx02::arrays(w,prim,u32(first),u32(count));cgx02::emit_packets(packet,cgx02::arrays_words);}
 C3Di_GetContext()->flags|=C3DiF_DrawUsed;
}
extern "C" void __wrap_C3D_DrawElements(GPU_Primitive_t prim,int count,int type,const void* indices){
 if(!cgx02::selected){__real_C3D_DrawElements(prim,count,type,indices);return;}
 const u32 pa=osConvertVirtToPhys(indices),base=C3Di_GetContext()->bufInfo.base_paddr;
 if(pa<base||type<0||type>1){__real_C3D_DrawElements(prim,count,type,indices);return;}
 const u32 index=(pa-base)|(u32(type)<<31),words=cgx02::elements_words(prim);
 if(cgx02::selected==1){
   u32 packet[30];citrogx::Words w(packet,packet+30);cgx02::elements(w,prim,u32(count),index);
   __real_C3D_DrawElements(prim,count,type,indices);
   ++cgx02::report.elements;if(!cgx02::exact_tail(packet,words))++cgx02::report.failed;return;
 }
 C3Di_UpdateContext();
 if(gpuCmdBuf&&gpuCmdBufOffset<=gpuCmdBufSize&&words<=gpuCmdBufSize-gpuCmdBufOffset){
    citrogx::Words w(gpuCmdBuf+gpuCmdBufOffset,gpuCmdBuf+gpuCmdBufSize);cgx02::elements(w,prim,u32(count),index);gpuCmdBufOffset+=words;
 }else{u32 packet[30];citrogx::Words w(packet,packet+30);cgx02::elements(w,prim,u32(count),index);cgx02::emit_packets(packet,words);}
 C3Di_GetContext()->flags|=C3DiF_DrawUsed;
}
