#ifndef PSP_DISPLAY_QUEUE_H
#define PSP_DISPLAY_QUEUE_H
#include "psp_scanout.h"
#include <string.h>

typedef struct { uint32_t address; unsigned stride,format; } DisplayBuffer;
typedef const uint8_t *(*DisplayMap)(void *,uint32_t,size_t);
typedef struct {
    DisplayBuffer active,pending;
    unsigned pending_valid;
    uint64_t vblanks;
} DisplayQueue;

static inline size_t display_bytes(DisplayBuffer b) {
    if (b.format>3 || b.stride<480 || b.stride>2048 || b.stride%64) return 0;
    return (size_t)b.stride*272*(b.format==3?4:2);
}
/* The address translator belongs to the caller; validation does not dereference
 * arbitrary guest addresses. Submission never snapshots pixels. */
static inline int display_submit(DisplayQueue *q,DisplayBuffer b,unsigned next,
                                 DisplayMap map,void *ctx) {
    if (!q || !map || next>1) return 0;
    if (b.address) {
        size_t n=display_bytes(b);
        if(!n || (b.address&15) || !map(ctx,b.address,n)) return 0;
    }
    if (next) { q->pending=b; q->pending_valid=1; }
    else { q->active=b; q->pending_valid=0; }
    return 1;
}
static inline void display_vblank(DisplayQueue *q) {
    q->vblanks++;
    if (q->pending_valid) { q->active=q->pending; q->pending_valid=0; }
}
static inline int display_render(const DisplayQueue *q,DisplayMap map,void *ctx,
                                 uint8_t *dst,size_t n) {
    if(!q || !map || !dst || n<400u*240*3) return 0;
    DisplayBuffer b=q->active;
    if(!b.address){memset(dst,0,400u*240*3);return 1;}
    size_t bytes=display_bytes(b);
    const uint8_t *p=bytes?map(ctx,b.address,bytes):NULL;
    return p && psp_scanout(p,bytes,b.stride,b.format,dst,n);
}
#endif
