#include "psp_display_queue.h"
#include <assert.h>
#include <stdio.h>
#ifdef __3DS__
#include <3ds.h>
#include <sys/stat.h>
#endif
enum { STRIDE=512, SIZE=STRIDE*272*4, OUT=400*240*3 };
#define A 0x04000000u
#define B (A+SIZE)
static uint8_t guest[SIZE*2],screen[OUT];
static const uint8_t *map(void *ctx,uint32_t addr,size_t n) {
    (void)ctx;
    /* Test fixture only: canonicalize the cached/uncached VRAM aliases. */
    addr &= ~0x40000000u;
    if(addr<A || n>sizeof guest || (size_t)(addr-A)>sizeof guest-n) return NULL;
    return guest+(addr-A);
}
static DisplayBuffer buffer(uint32_t address){return (DisplayBuffer){address,STRIDE,3};}
static void fill(uint32_t addr,unsigned r,unsigned g,unsigned b) {
    uint8_t *p=guest+(addr-A);
    for(unsigned i=0;i<SIZE;i+=4){p[i]=r;p[i+1]=g;p[i+2]=b;p[i+3]=255;}
}
static void pixel(unsigned r,unsigned g,unsigned b) {
    uint8_t *p=screen+(200*240+119)*3;
    assert(p[0]==b && p[1]==g && p[2]==r);
}
static void render(DisplayQueue *q) {assert(display_render(q,map,NULL,screen,OUT));}
static void test_queue(void) {
    DisplayQueue q={0};
    fill(A,255,0,0);fill(B,0,0,255);
    render(&q);pixel(0,0,0);
    assert(display_submit(&q,buffer(A),0,map,NULL));render(&q);pixel(255,0,0);
    assert(display_submit(&q,buffer(B|0x40000000u),1,map,NULL));
    assert(q.active.address==A && q.pending_valid);render(&q);pixel(255,0,0);
    assert(!display_submit(&q,buffer(B+SIZE-16),1,map,NULL));
    assert(!display_submit(&q,buffer(A+1),0,map,NULL));
    assert(!display_submit(&q,buffer(A),2,map,NULL));
    assert(q.pending.address==(B|0x40000000u));
    display_vblank(&q);assert(q.vblanks==1 && !q.pending_valid);render(&q);pixel(0,0,255);
    fill(B,0,255,0);render(&q);pixel(0,255,0); /* Live source, no stale copy. */
    assert(display_submit(&q,buffer(0),1,map,NULL));render(&q);pixel(0,255,0);
    display_vblank(&q);render(&q);pixel(0,0,0);
    assert(display_submit(&q,buffer(B),1,map,NULL));
    assert(display_submit(&q,buffer(A),0,map,NULL));
    display_vblank(&q);render(&q);pixel(255,0,0);
    puts("PASS queue");
}
#ifdef __3DS__
#define DIR "sdmc:/3ds/arm11-display-queue/"
static void report(const char *s){FILE *f=fopen(DIR "report.txt","a");assert(f);fprintf(f,"%s\n",s);assert(fclose(f)==0);}
static int ready(unsigned i){char path[128];snprintf(path,sizeof path,DIR "advance%u",i);FILE *f=fopen(path,"r");if(!f)return 0;fclose(f);return 1;}
static void present(void){
    u16 w,h;u8 *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
    assert(w==240 && h==400);memcpy(fb,screen,OUT);
    gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
}
#endif
int main(void) {
#ifdef __3DS__
    gfxInitDefault();gfxSetDoubleBuffering(GFX_TOP,true);
    consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir(DIR,0777);remove(DIR "report.txt");
#endif
    test_queue();
#ifdef __3DS__
    report("PASS queue");
    DisplayQueue q={0};
    fill(A,255,0,0);fill(B,0,0,255);
    assert(display_submit(&q,buffer(A),0,map,NULL));
    assert(display_submit(&q,buffer(B|0x40000000u),1,map,NULL));
    unsigned stage=0,frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        render(&q);present();
        if(++frames==30){
            const char *labels[]={"phase=red-pending","phase=blue-latched","phase=green-live-write","phase=black-disabled"};
            report(labels[stage]);puts(labels[stage]);
        }
        if(stage<3 && frames>=30 && ready(stage+1)){
            if(stage==0)display_vblank(&q);
            if(stage==1)fill(B,0,255,0);
            if(stage==2){assert(display_submit(&q,buffer(0),1,map,NULL));display_vblank(&q);}
            stage++;frames=0;
        }
    }
    gfxExit();
#endif
    return 0;
}
