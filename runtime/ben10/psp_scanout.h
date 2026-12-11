#ifndef PSP_SCANOUT_H
#define PSP_SCANOUT_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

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
    /* Precompute the source row offsets once per frame; write contiguous
     * rotated destination columns. In 8888 mode there is no format test,
     * integer division or conversion in the per-pixel loop. */
    size_t rows[VIEW_H];
    for (unsigned y=0; y<VIEW_H; ++y)
        rows[y]=(size_t)(y*H/VIEW_H)*stride*bpp;
    for (unsigned x=0; x<DW; ++x) {
        const size_t sx=(size_t)(x*W/DW)*bpp;
        uint8_t *column=dst+(size_t)x*DH*3u;
        memset(column,0,(DH-TOP-VIEW_H)*3u);
        memset(column+(DH-TOP)*3u,0,TOP*3u);
        uint8_t *q=column+(DH-1-TOP)*3u;
        if (format==3) {
            for (unsigned y=0; y<VIEW_H; ++y,q-=3) {
                const uint8_t *p=src+rows[y]+sx;
                q[0]=p[2]; q[1]=p[1]; q[2]=p[0];
            }
        } else {
            for (unsigned y=0; y<VIEW_H; ++y,q-=3) {
                const uint8_t *p=src+rows[y]+sx;
                unsigned v=p[0]|((unsigned)p[1]<<8);
                uint8_t r,g,b;
                switch (format) {
                case 0: r=(v&31)*255/31; g=((v>>5)&63)*255/63; b=((v>>11)&31)*255/31; break;
                case 1: r=(v&31)*255/31; g=((v>>5)&31)*255/31; b=((v>>10)&31)*255/31; break;
                default: r=(v&15)*17; g=((v>>4)&15)*17; b=((v>>8)&15)*17; break;
                }
                q[0]=b; q[1]=g; q[2]=r;
            }
        }
    }
    return 1;
}
#endif
