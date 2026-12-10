#include "../3ds-test/source/poe_ge_texture.h"
#include <assert.h>
#include <string.h>
int main(void) {
    uint8_t palette[1024]={0}, out[4]={0}, src=0x12;
    /* overlapping bit 4: OR preserves index 0x12, addition would use 0x22 */
    palette[0x12*4]=0xf1; palette[0x12*4+3]=0xff;
    palette[0x22*4+1]=0x99;
    assert(poe_ge_texture_decode_ex(&src,1,1,1,1,5,0,palette,sizeof palette,3,256,0,255,1,out,sizeof out)==POE_GE_TEX_OK);
    assert(out[0]==0xf1 && out[1]==0 && out[3]==0xff);
    /* RGBA8888 start bit wraps at 256 entries. */
    memset(out,0,sizeof out);
    assert(poe_ge_texture_decode_ex(&src,1,1,1,1,5,0,palette,sizeof palette,3,256,0,255,16,out,sizeof out)==POE_GE_TEX_OK);
    assert(out[0]==0xf1 && out[3]==0xff);
    /* 16-bit palette retains the same high bit (512 entries). */
    memset(palette,0,sizeof palette); src=2;
    palette[258*2]=0x1f; palette[258*2+1]=0x80;
    assert(poe_ge_texture_decode_ex(&src,1,1,1,1,5,0,palette,sizeof palette,1,512,0,255,16,out,sizeof out)==POE_GE_TEX_OK);
    assert(out[0]==255 && out[1]==0 && out[2]==0 && out[3]==255);
    /* Shift and mask are applied before OR. */
    memset(palette,0,sizeof palette); src=0xa4;
    palette[0x12*4+2]=0x77; palette[0x12*4+3]=0xff;
    assert(poe_ge_texture_decode_ex(&src,1,1,1,1,5,0,palette,sizeof palette,3,256,1,3,1,out,sizeof out)==POE_GE_TEX_OK);
    assert(out[2]==0x77 && out[3]==0xff);
    return 0;
}
