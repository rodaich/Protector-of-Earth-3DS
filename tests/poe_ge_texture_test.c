#include "poe_ge_texture.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
int main(void){
 uint8_t src[8]={0x1F,0x00,0xE0,0x07,0x00,0x00,0xFF,0xFF},out[64];
 assert(poe_ge_texture_decode(src,sizeof(src),2,2,2,0,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_OK);
 assert(out[0]>245&&out[1]<5&&out[2]<5&&out[3]==255);
 assert(out[4]<5&&out[5]>245&&out[6]<5&&out[7]==255);
 {uint8_t idx[2]={0x20,0x00},pal[16]={0x1F,0,0xE0,7,0,0,0,0,0,0,0,0,0,0,0,0};
  assert(poe_ge_texture_decode_ex(idx,sizeof(idx),2,1,2,4,0,pal,sizeof(pal),0,8,1,0x0F,0,out,8)==POE_GE_TEX_OK);
  assert(out[0]>245&&out[4]<5&&out[5]>245);}
 assert(poe_ge_texture_decode(src,1,2,2,2,0,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_BOUNDS);
 assert(poe_ge_texture_decode(src,sizeof(src),2,2,2,11,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_INVALID);
 /* DXT1: one opaque red 4x4 block. */
 {uint8_t dxt1[8]={0x00,0xF8,0x00,0x00,0,0,0,0};
  assert(poe_ge_texture_decode(dxt1,sizeof(dxt1),4,4,4,8,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_OK);
  assert(out[0]>245&&out[1]<5&&out[2]<5&&out[3]==255);
  {uint8_t swizzled[128]={0x00,0xF8,0x00,0x00,0,0,0,0};
   assert(poe_ge_texture_decode(swizzled,sizeof(swizzled),4,4,4,8,1,0,0,0,0,out,sizeof(out))==POE_GE_TEX_OK);
   assert(out[0]>245&&out[3]==255);}
 }
 /* DXT3 explicit alpha nibble 0xF and red block. */
 {uint8_t dxt3[16];memset(dxt3,0xFF,sizeof(dxt3));dxt3[8]=0x00;dxt3[9]=0xF8;dxt3[12]=dxt3[13]=dxt3[14]=dxt3[15]=0;
  assert(poe_ge_texture_decode(dxt3,sizeof(dxt3),4,4,4,9,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_OK);
  assert(out[0]>245&&out[3]==255);}
 /* DXT5 alpha endpoint 255 with selector zero and red block. */
 {uint8_t dxt5[16]={255,0,0,0,0,0,0,0,0,0xF8,0,0,0,0,0,0};
  assert(poe_ge_texture_decode(dxt5,sizeof(dxt5),4,4,4,10,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_OK);
  assert(out[0]>245&&out[3]==255);}
 return 0;
}
