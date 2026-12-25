/* Only public mathematical codec initialization. No input packets, music,
 * game files, decoded samples, or assets are read or produced. */
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
#include <libavutil/cpu.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
static uint64_t d(double x){uint64_t b;memcpy(&b,&x,8);return b;}
static uint32_t f(float x){uint32_t b;memcpy(&b,&x,4);return b;}
#define D1(n) double __real_##n(double);double __wrap_##n(double x){double y=__real_##n(x);printf(#n " %016" PRIx64 " 0 %016" PRIx64 "\n",d(x),d(y));return y;}
#define F1(n) float __real_##n(float);float __wrap_##n(float x){float y=__real_##n(x);printf(#n " %08" PRIx32 " 0 %08" PRIx32 "\n",f(x),f(y));return y;}
#define D2(n) double __real_##n(double,double);double __wrap_##n(double x,double z){double y=__real_##n(x,z);printf(#n " %016" PRIx64 " %016" PRIx64 " %016" PRIx64 "\n",d(x),d(z),d(y));return y;}
#define F2(n) float __real_##n(float,float);float __wrap_##n(float x,float z){float y=__real_##n(x,z);printf(#n " %08" PRIx32 " %08" PRIx32 " %08" PRIx32 "\n",f(x),f(z),f(y));return y;}
D1(sin) D1(cos) F1(sinf) F1(cosf) D2(pow) F2(powf) D1(exp2) F1(exp2f) D1(exp) D1(log) D1(log10) D1(atan) D2(atan2) D1(sinh) D1(cosh) D1(floor) D1(ceil)
void __real_sincos(double,double*,double*);void __wrap_sincos(double x,double*s,double*c){__real_sincos(x,s,c);printf("sin %016" PRIx64 " 0 %016" PRIx64 "\n",d(x),d(*s));printf("cos %016" PRIx64 " 0 %016" PRIx64 "\n",d(x),d(*c));}
int main(void){av_force_cpu_flags(0);const AVCodec*dec=avcodec_find_decoder(AV_CODEC_ID_ATRAC3P);if(!dec)return 1;AVCodecContext*c=avcodec_alloc_context3(dec);if(!c)return 1;c->thread_count=1;c->sample_rate=44100;c->block_align=376;c->bit_rate=64772;av_channel_layout_default(&c->ch_layout,2);int ok=avcodec_open2(c,dec,NULL);avcodec_free_context(&c);return ok<0;}
