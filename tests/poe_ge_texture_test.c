#include "poe_ge_texture.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
int main(void){
 uint8_t src[8]={0x00,0xF8,0xE0,0x07,0x1F,0x00,0xFF,0xFF},out[16];
 assert(poe_ge_texture_decode(src,sizeof(src),2,2,2,0,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_OK);
 assert(out[0]>245&&out[1]<5&&out[2]<5&&out[3]==255);
 assert(out[4]<5&&out[5]>245&&out[6]<5&&out[7]==255);
 {uint8_t idx[2]={0x10,0x00},pal[8]={0x00,0xF8,0xE0,0x07,0,0,0,0};
  assert(poe_ge_texture_decode(idx,sizeof(idx),2,1,2,4,0,pal,sizeof(pal),0,2,out,8)==POE_GE_TEX_OK);
  assert(out[0]>245&&out[4]<5&&out[5]>245);}
 assert(poe_ge_texture_decode(src,1,2,2,2,0,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_BOUNDS);
 assert(poe_ge_texture_decode(src,sizeof(src),2,2,2,8,0,0,0,0,0,out,sizeof(out))==POE_GE_TEX_INVALID);
 return 0;
}
