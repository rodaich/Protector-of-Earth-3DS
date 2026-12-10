#include "poe_ge_texture.h"
#include <limits.h>
#include <string.h>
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
static size_t pixel_bytes(uint8_t f){return f<=2?2u:(f==3||f==7?4u:(f==5?1u:(f==6?2u:0u)));}
static int source_offset(uint32_t x,uint32_t y,uint32_t bw,uint8_t f,int sw,size_t*out){
 size_t bpp=pixel_bytes(f);
 if(!sw){*out=f==4?(size_t)y*((bw+1u)/2u)+x/2u:((size_t)y*bw+x)*bpp;return 1;}
 {size_t row_bytes=f==4?((size_t)bw+1u)/2u:(size_t)bw*bpp;
  size_t blocks=(row_bytes+15u)/16u;
  size_t tile=(size_t)(y/8u)*blocks+(f==4?(x/32u):(((size_t)x*bpp)/16u));
  size_t inrow=(size_t)(y&7u)*16u+(f==4?((x&31u)/2u):(((size_t)x*bpp)&15u));
  *out=tile*128u+inrow;return 1;}
}
static void rgb565(uint16_t c,uint8_t*out){out[0]=e5((c>>11)&31u);out[1]=e6((c>>5)&63u);out[2]=e5(c&31u);out[3]=255;}
static void mix_color(const uint8_t*a,const uint8_t*b,unsigned wa,unsigned wb,unsigned den,uint8_t*out){
 unsigned k;for(k=0;k<3;k++)out[k]=(uint8_t)((a[k]*wa+b[k]*wb)/den);out[3]=255;
}
static void decode_dxt_color(const uint8_t*b,int force_four,uint8_t colors[4][4]){
 /* PSP stores selectors first, followed by the two RGB565 endpoints. */
 uint16_t c0=rd16(b+4),c1=rd16(b+6);rgb565(c0,colors[0]);rgb565(c1,colors[1]);
 if(c0>c1||force_four){mix_color(colors[0],colors[1],2,1,3,colors[2]);mix_color(colors[0],colors[1],1,2,3,colors[3]);}
 else {mix_color(colors[0],colors[1],1,1,2,colors[2]);memset(colors[3],0,4);}
}
static size_t dxt_block_offset(uint32_t bx,uint32_t by,uint32_t blocks_x,size_t block_bytes,int sw){
 if(!sw)return ((size_t)by*blocks_x+bx)*block_bytes;
 {
  const size_t row_bytes=(size_t)blocks_x*block_bytes;
  const size_t tiles_per_row=(row_bytes+15u)/16u;
  const size_t byte_x=(size_t)bx*block_bytes;
  const size_t tile=(size_t)(by/8u)*tiles_per_row+byte_x/16u;
  return tile*128u+(size_t)(by&7u)*16u+(byte_x&15u);
 }
}
static PoeGeTextureResult decode_dxt(const uint8_t*src,size_t src_size,uint32_t w,uint32_t h,uint32_t bw,uint8_t fmt,int sw,uint8_t*out,size_t out_size){
 uint32_t bx,by,blocks_x=(bw+3u)/4u,blocks_y=(h+3u)/4u;size_t block_bytes=fmt==8?8u:16u;
 if((size_t)w*h>SIZE_MAX/4u||out_size<(size_t)w*h*4u)return POE_GE_TEX_BOUNDS;
 if(blocks_x>SIZE_MAX/block_bytes||blocks_x*block_bytes>SIZE_MAX/blocks_y)return POE_GE_TEX_BOUNDS;
 if(sw){
  const size_t row_bytes=(size_t)blocks_x*block_bytes;
  const size_t required=((row_bytes+15u)/16u)*((blocks_y+7u)/8u)*128u;
  if(required>src_size)return POE_GE_TEX_BOUNDS;
 } else if((size_t)blocks_x*blocks_y*block_bytes>src_size)return POE_GE_TEX_BOUNDS;
 for(by=0;by<blocks_y;by++)for(bx=0;bx<blocks_x;bx++){
  const uint8_t*b=src+dxt_block_offset(bx,by,blocks_x,block_bytes,sw);const uint8_t*cb=b;
  uint8_t colors[4][4];uint32_t selectors=rd32(cb);unsigned py,px;
  decode_dxt_color(cb,fmt!=8,colors);
  for(py=0;py<4;py++)for(px=0;px<4;px++){
   uint32_t x=bx*4u+px,y=by*4u+py;unsigned si=(selectors>>(2u*(py*4u+px)))&3u;uint8_t*p;
   if(x>=w||y>=h) continue;
    p=out+((size_t)y*w+x)*4u;
    memcpy(p,colors[si],4);
   if(fmt==9){uint64_t alpha=0;unsigned i;for(i=0;i<8;i++)alpha|=(uint64_t)b[8u+i]<<(8u*i);p[3]=(uint8_t)(((alpha>>(4u*(py*4u+px)))&15u)*17u);}
   else if(fmt==10){
    uint8_t a0=b[14],a1=b[15];uint64_t bits=0;unsigned i,ai;
    for(i=0;i<6;i++) bits|=(uint64_t)b[8u+i]<<(8u*i);
     ai=(unsigned)((bits>>(3u*(py*4u+px)))&7u);
    if(ai==0)p[3]=a0;else if(ai==1)p[3]=a1;else if(a0>a1)p[3]=(uint8_t)(((8u-ai)*a0+(ai-1u)*a1)/7u);
    else if(ai<6)p[3]=(uint8_t)(((6u-ai)*a0+(ai-1u)*a1)/5u);else p[3]=ai==6?0:255;
   }
  }
 }
 return POE_GE_TEX_OK;
}
PoeGeTextureResult poe_ge_texture_decode_ex(const uint8_t*src,size_t src_size,uint32_t w,uint32_t h,uint32_t bw,uint8_t fmt,int sw,
 const uint8_t*clut,size_t clut_size,uint8_t cf,uint32_t entries,uint8_t shift,uint8_t mask,uint8_t start,uint8_t*out,size_t out_size){
 size_t pixels;uint32_t x,y;
 if(!src||!out||!w||!h||bw<w||fmt>10)return POE_GE_TEX_INVALID;
 if((size_t)w>SIZE_MAX/(size_t)h)return POE_GE_TEX_BOUNDS;
 pixels=(size_t)w*h;if(pixels>SIZE_MAX/4u||out_size<pixels*4u)return POE_GE_TEX_BOUNDS;
 if(fmt>=8)return decode_dxt(src,src_size,w,h,bw,fmt,sw,out,out_size);
 if(fmt>=4&&(cf>3||!clut||!entries||shift>31))return POE_GE_TEX_INVALID;
 for(y=0;y<h;y++)for(x=0;x<w;x++){
  size_t off=0;uint32_t raw=0;const uint8_t*p;
  source_offset(x,y,bw,fmt,sw,&off);
  if(fmt<4){size_t n=pixel_bytes(fmt);if(off>src_size||n>src_size-off)return POE_GE_TEX_BOUNDS;p=src+off;raw=n==2?rd16(p):rd32(p);color(raw,fmt,out+((size_t)y*w+x)*4u);}
  else{
   if(fmt==4){if(off>=src_size)return POE_GE_TEX_BOUNDS;raw=(x&1u)?(src[off]>>4):(src[off]&15u);}
   else {size_t n=pixel_bytes(fmt);if(off>src_size||n>src_size-off)return POE_GE_TEX_BOUNDS;raw=n==1?src[off]:(n==2?rd16(src+off):rd32(src+off));}
   {size_t cb=pixel_bytes(cf),co;/* PSP CLUT start bits are ORed, not added; palette addressing wraps
     * at the 1024-byte hardware table (256 RGBA8888 or 512 16-bit entries). */
    uint32_t ci=((raw>>shift)&mask)|(((uint32_t)start<<4)&(cf==3u?0xFFu:0x1FFu));
    if(ci>=entries||ci>SIZE_MAX/cb) return POE_GE_TEX_BOUNDS;
     co=(size_t)ci*cb;
    if(co>clut_size||cb>clut_size-co)return POE_GE_TEX_BOUNDS;
    color(cb==2?rd16(clut+co):rd32(clut+co),cf,out+((size_t)y*w+x)*4u);}
  }
 }
 return POE_GE_TEX_OK;
}
PoeGeTextureResult poe_ge_texture_decode(const uint8_t*src,size_t src_size,uint32_t w,uint32_t h,uint32_t bw,uint8_t fmt,int sw,
 const uint8_t*clut,size_t clut_size,uint8_t cf,uint32_t entries,uint8_t*out,size_t out_size){
 return poe_ge_texture_decode_ex(src,src_size,w,h,bw,fmt,sw,clut,clut_size,cf,entries,0,0xFF,0,out,out_size);
}
