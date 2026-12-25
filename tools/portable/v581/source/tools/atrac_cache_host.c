/* Local builder codec conversion; no proprietary data is shipped.
 * Decode exactly the runtime's fixed ATRAC3+ packets, never demux/trim.
 * Output ATPCM01 records with original packet, PCM byte CRC, and exact
 * little-endian runtime truncation. Runtime audit must validate parity. */
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
#include <libavutil/cpu.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <inttypes.h>
#include <limits.h>
#if defined(_WIN32)
#define SEEK64 _fseeki64
#else
#define SEEK64 fseeko
#endif
static uint16_t rd16(const uint8_t*p){return (uint16_t)p[0]|(uint16_t)p[1]<<8;}
static uint32_t rd32(const uint8_t*p){return (uint32_t)rd16(p)|((uint32_t)rd16(p+2)<<16);}
static void wr32(uint8_t*p,uint32_t x){p[0]=(uint8_t)x;p[1]=(uint8_t)(x>>8);p[2]=(uint8_t)(x>>16);p[3]=(uint8_t)(x>>24);}
static void wr64(uint8_t*p,uint64_t x){wr32(p,(uint32_t)x);wr32(p+4,(uint32_t)(x>>32));}
static int16_t pcm16(float x){if(!isfinite(x))return 0;float y=x*32768.0f;if(y<-32768.0f)y=-32768.0f;if(y>32767.0f)y=32767.0f;return(int16_t)y;}
static uint32_t crc_table[256];
static void crc_init(void){for(uint32_t i=0;i<256;i++){uint32_t x=i;for(int j=0;j<8;j++)x=(x>>1)^((x&1)?0xedb88320u:0u);crc_table[i]=x;}}
static uint32_t crc32_data(const uint8_t*p,size_t n){uint32_t x=~0u;for(size_t i=0;i<n;i++)x=(x>>8)^crc_table[(x^p[i])&255];return ~x;}
static int writeall(FILE*f,const void*p,size_t n){return fwrite(p,1,n,f)==n;}
int main(int argc,char**argv){
 if(argc!=4){fprintf(stderr,"usage: atrac_cache_host resource_file riff_offset output.apc\n");return 2;}
 FILE*in=NULL,*out=NULL;AVCodecContext*codec=NULL;AVFrame*frame=NULL;AVPacket*packet=NULL;uint8_t*prefix=NULL;int result=1;
 const uint64_t base=strtoull(argv[2],NULL,10);uint8_t riff[12],chunk[8],fmt[256],header[64]={0};
 uint32_t fmtlen=0,dataoff=0,datalen=0;uint64_t riffsize=0;
 in=fopen(argv[1],"rb");if(!in||SEEK64(in,base,SEEK_SET)||fread(riff,1,12,in)!=12||memcmp(riff,"RIFF",4)||memcmp(riff+8,"WAVE",4))goto done;
 riffsize=(uint64_t)rd32(riff+4)+8;uint64_t at=12;
 while(at+8<=riffsize&&at<65536){
  if(SEEK64(in,base+at,SEEK_SET)||fread(chunk,1,8,in)!=8)goto done;
  uint32_t n=rd32(chunk+4);if(at+8ull+n>riffsize)goto done;
  if(!memcmp(chunk,"fmt ",4)){if(n<40||n>sizeof(fmt)||fread(fmt,1,n,in)!=n)goto done;fmtlen=n;}
  if(!memcmp(chunk,"data",4)){dataoff=(uint32_t)at+8;datalen=n;break;}
  at+=8ull+n+(n&1);
 }
 if(fmtlen<40||!dataoff||rd16(fmt)!=0xfffe||rd32(fmt+24)!=0xe923aabfu||rd16(fmt+2)!=2||rd16(fmt+12)!=376||datalen<376||datalen%376)goto done;
 const uint32_t rate=rd32(fmt+4),block=376,ch=2,samples=2048,nframes=datalen/block,prefixlen=dataoff+block,recsize=block+12+samples*ch*2;
 if(rate<8000||rate>48000||prefixlen>65536)goto done;
 prefix=malloc(prefixlen);if(!prefix||SEEK64(in,base,SEEK_SET)||fread(prefix,1,prefixlen,in)!=prefixlen)goto done;
 uint64_t key=14695981039346656037ull;for(uint32_t i=0;i<prefixlen;i++)key=(key^prefix[i])*1099511628211ull;
 av_force_cpu_flags(0); /* scalar codec implementation, audit in actual ARM runtime */
 const AVCodec*dec=avcodec_find_decoder(AV_CODEC_ID_ATRAC3P);if(!dec)goto done;
 codec=avcodec_alloc_context3(dec);frame=av_frame_alloc();packet=av_packet_alloc();if(!codec||!frame||!packet)goto done;
 codec->thread_count=1;codec->sample_rate=(int)rate;codec->block_align=(int)block;codec->bit_rate=(int64_t)rd32(fmt+8)*8;av_channel_layout_default(&codec->ch_layout,ch);
 if(avcodec_open2(codec,dec,NULL)<0)goto done;
 out=fopen(argv[3],"wb");if(!out)goto done;
 memcpy(header,"ATPCM01",7);wr32(header+8,1);wr32(header+12,64+prefixlen);wr32(header+16,dataoff);wr32(header+20,datalen);wr32(header+24,block);wr32(header+28,ch);wr32(header+32,samples);wr32(header+36,nframes);wr32(header+40,prefixlen);wr32(header+44,recsize);wr64(header+48,key);wr64(header+56,64ull+prefixlen+(uint64_t)nframes*recsize);
 if(!writeall(out,header,64)||!writeall(out,prefix,prefixlen)||SEEK64(in,base+dataoff,SEEK_SET))goto done;
 crc_init();uint64_t count=0,nzs=0;
 for(uint32_t i=0;i<nframes;i++){
  uint8_t encoded[376],pcm[8192]={0},meta[12];if(fread(encoded,1,block,in)!=block)goto done;
  av_frame_unref(frame);
  if(packet->buf&&packet->size==(int)block){if(av_packet_make_writable(packet)<0)goto done;}else {av_packet_unref(packet);if(av_new_packet(packet,block)<0)goto done;}
  memcpy(packet->data,encoded,block);
  if(avcodec_send_packet(codec,packet)<0||avcodec_receive_frame(codec,frame)<0)goto done;
  int n=frame->nb_samples,fmtid=frame->format;uint32_t nz=0;
  if(n<0||n>(int)samples||frame->ch_layout.nb_channels!=(int)ch||(fmtid!=AV_SAMPLE_FMT_FLTP&&fmtid!=AV_SAMPLE_FMT_FLT&&fmtid!=AV_SAMPLE_FMT_S16P&&fmtid!=AV_SAMPLE_FMT_S16))goto done;
  for(int j=0;j<n;j++)for(unsigned c=0;c<ch;c++){
   int16_t x;
   if(fmtid==AV_SAMPLE_FMT_FLTP||fmtid==AV_SAMPLE_FMT_FLT){float f=fmtid==AV_SAMPLE_FMT_FLTP?((const float*)frame->extended_data[c])[j]:((const float*)frame->extended_data[0])[j*ch+c];x=pcm16(f);}
   else x=fmtid==AV_SAMPLE_FMT_S16P?((const int16_t*)frame->extended_data[c])[j]:((const int16_t*)frame->extended_data[0])[j*ch+c];
   uint32_t atout=(j*ch+c)*2u;pcm[atout]=(uint8_t)x;pcm[atout+1]=(uint8_t)((uint16_t)x>>8);nz+=x!=0;
  }
  wr32(meta,(uint32_t)n);wr32(meta+4,nz);wr32(meta+8,crc32_data(pcm,(size_t)n*ch*2u));
  if(!writeall(out,encoded,block)||!writeall(out,meta,sizeof(meta))||!writeall(out,pcm,sizeof(pcm)))goto done;
  count+=(uint64_t)n*ch;nzs+=nz;
 }
 if(fflush(out))goto done;
 printf("frames=%u channel_samples=%" PRIu64 " nonzero=%" PRIu64 " key=%016" PRIx64 "\n",nframes,count,nzs,key);
 result=0;
done:
 if(out){fclose(out);if(result)remove(argv[3]);}
 if(in)fclose(in);free(prefix);av_packet_free(&packet);av_frame_free(&frame);avcodec_free_context(&codec);
 if(result)fprintf(stderr,"cache conversion refused; no partial output retained\n");
 return result;
}
