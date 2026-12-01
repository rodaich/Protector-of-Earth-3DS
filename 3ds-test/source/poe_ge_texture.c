#include "poe_ge_texture.h"
#include <limits.h>
static uint16_t rd16(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t rd32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint8_t e5(unsigned x){return (uint8_t)((x<<3)|(x>>2));}
static uint8_t e6(unsigned x){return (uint8_t)((x<<2)|(x>>4));}
static uint8_t e4(unsigned x){return (uint8_t)((x<<4)|x);}
static void color(uint32_t v,uint8_t f,uint8_t*out){
 if(f==0){out[0]=e5(v&31);out[1]=e6((v>>5)&63);out[2]=e5((v>>11)&31);out[3]=255;}
 else if(f==1){out[0]=e5(v&31);out[1]=e5((v>>5)&31);out[2]=e5((v>>10)&31);out[3]=(v&0x8000)?255:0;}
 else if(f==2){out[0]=e4(v&15);out[1]=e4((v>>4)&15);out[2]=e4((v>>8)&15);out[3]=e4((v>>12)&15);}
 else {out[0]=(uint8_t)v;out[1]=(uint8_t)(v>>8);out[2]=(uint8_t)(v>>16);out[3]=(uint8_t)(v>>24);}
}
static size_t pixel_bytes(uint8_t f){return f<=2?2u:(f==3?4u:(f==5?1u:(f==6?2u:(f==7?4u:0u))));}
static int source_offset(uint32_t x,uint32_t y,uint32_t bw,uint8_t f,int sw,size_t*out){
 size_t bpp=pixel_bytes(f);
 if(!sw){*out=f==4?(size_t)y*((bw+1u)/2u)+x/2u:((size_t)y*bw+x)*bpp;return 1;}
 {size_t row_bytes=f==4?((size_t)bw+1u)/2u:(size_t)bw*bpp;
  size_t blocks=(row_bytes+15u)/16u;
  size_t tile=(size_t)(y/8u)*blocks+(f==4?(x/32u):(((size_t)x*bpp)/16u));
  size_t inrow=(size_t)(y&7u)*16u+(f==4?((x&31u)/2u):(((size_t)x*bpp)&15u));
  *out=tile*128u+inrow;return 1;}
}
PoeGeTextureResult poe_ge_texture_decode(const uint8_t*src,size_t src_size,uint32_t w,uint32_t h,uint32_t bw,uint8_t fmt,int sw,
 const uint8_t*clut,size_t clut_size,uint8_t cf,uint32_t entries,uint8_t*out,size_t out_size){
 size_t pixels;uint32_t x,y;
 if(!src||!out||!w||!h||bw<w||fmt>7)return POE_GE_TEX_INVALID;
 if((size_t)w>SIZE_MAX/(size_t)h) return POE_GE_TEX_BOUNDS;
 pixels=(size_t)w*h;
 if(pixels>SIZE_MAX/4u||out_size<pixels*4u)return POE_GE_TEX_BOUNDS;
 if(fmt>=4&&(cf>3||!clut||!entries))return POE_GE_TEX_INVALID;
 for(y=0;y<h;y++)for(x=0;x<w;x++){
  size_t off=0;uint32_t raw=0;const uint8_t*p;
  source_offset(x,y,bw,fmt,sw,&off);
  if(fmt<4){size_t n=pixel_bytes(fmt);if(off>src_size||n>src_size-off)return POE_GE_TEX_BOUNDS;p=src+off;raw=n==2?rd16(p):rd32(p);color(raw,fmt,out+((size_t)y*w+x)*4u);}
  else{
   if(fmt==4){if(off>=src_size)return POE_GE_TEX_BOUNDS;raw=(x&1u)?(src[off]>>4):(src[off]&15u);}
   else {size_t n=pixel_bytes(fmt);if(off>src_size||n>src_size-off)return POE_GE_TEX_BOUNDS;raw=n==1?src[off]:(n==2?rd16(src+off):rd32(src+off));}
   {size_t cb=pixel_bytes(cf),co;if(raw>=entries||raw>SIZE_MAX/cb)return POE_GE_TEX_BOUNDS;co=(size_t)raw*cb;if(co>clut_size||cb>clut_size-co)return POE_GE_TEX_BOUNDS;color(cb==2?rd16(clut+co):rd32(clut+co),cf,out+((size_t)y*w+x)*4u);}
  }
 }
 return POE_GE_TEX_OK;
}
