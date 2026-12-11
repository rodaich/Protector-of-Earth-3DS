#ifndef PSP_SCANOUT_H
#define PSP_SCANOUT_H
#include <stddef.h>
#include <stdint.h>

/* Linear PSP display buffer -> rotated RGB8/BGR Nintendo 3DS top screen.
 * Source is read-only. Alpha is ignored by display scanout.
 * Returns 0 if the input or output extent is invalid; no pixels are written.
 * The caller must synchronize the guest's writes before calling this function.
 */
static inline int psp_scanout(const uint8_t *src, size_t bytes, unsigned stride,
                              unsigned format, uint8_t *dst, size_t dstbytes) {
    enum { W=480, H=272, DW=400, DH=240, VIEW_H=227, TOP=6 };
    unsigned bpp = format == 3 ? 4 : 2;
    if (!src || !dst || format > 3 || stride < W || stride > 2048 ||
        (stride % 64) != 0 || bytes < (size_t)stride * H*bpp ||
        dstbytes < DW*DH*3u) return 0;
    for (unsigned x=0; x<DW; ++x) {
        unsigned sx=x*W/DW;
        for (unsigned y=0; y<DH; ++y) {
            uint8_t r=0,g=0,b=0;
            if (y>=TOP && y<TOP+VIEW_H) {
                unsigned sy=(y-TOP)*H/VIEW_H;
                const uint8_t *p=src+((size_t)sy*stride+sx)*bpp;
                unsigned v=p[0]|((unsigned)p[1]<<8);
                switch (format) {
                case 0: r=(v&31)*255/31; g=((v>>5)&63)*255/63; b=((v>>11)&31)*255/31; break;
                case 1: r=(v&31)*255/31; g=((v>>5)&31)*255/31; b=((v>>10)&31)*255/31; break;
                case 2: r=(v&15)*17; g=((v>>4)&15)*17; b=((v>>8)&15)*17; break;
                case 3: r=p[0]; g=p[1]; b=p[2]; break;
                }
            }
            uint8_t *q=dst+((size_t)x*DH+(DH-1-y))*3;
            q[0]=b; q[1]=g; q[2]=r;
        }
    }
    return 1;
}
#endif
