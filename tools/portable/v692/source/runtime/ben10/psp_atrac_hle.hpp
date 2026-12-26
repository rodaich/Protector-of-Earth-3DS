#pragma once
// Generic PSP ATRAC buffered service. The encoded stream stays in guest RAM;
// only one compressed packet and one decoded frame are retained per context.
// The first streaming buffer is compacted on refill. Exact priming and second-buffer semantics remain pending.
#include "psp_atrac_stream.hpp"
#include "psp_atrac_cache_permits_v578.hpp"
#include <new>
#include "psp_runtime_v21.hpp"
#include "psprecomp/runtime.hpp"
#include "psprecomp/guest_memory.hpp"
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
#include <libavutil/mem.h>
}
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
namespace ben10 {
namespace atrac_detail {
constexpr uint32_t bad_id=0x80630005u, bad_data=0x80630008u,
    unknown_format=0x80630006u, no_id=0x80630003u, finished=0x80630024u;
inline void atrac_report(const char *status, uint32_t a, uint32_t b, uint32_t c) {
    if(auto *file=std::fopen("sdmc:/3ds/psp-iso/media-report.txt","a")){
        std::fprintf(file,"atrac=%s a=%u b=%u c=%u\n",status,a,b,c);
        std::fclose(file);
    }
}
struct Track {
    StreamWindow window;
    std::unique_ptr<v578::Reader> cache578;
    bool cache_poison578=false;
    uint32_t data{}, bytes{}, block{}, channels{}, rate{}, samples{}, bitrate{}, buffer{}, buffer_size{}, data_offset{};
    int loops{};
    uint32_t end_sample{}, loop_start=uint32_t(-1), loop_end=uint32_t(-1);
    unsigned decoded_frames{}, decode_failures{}, output_failures{};
    uint64_t nonzero_samples{};
    AVCodecContext *codec{};
    AVFrame *frame{};
    AVPacket *packet{};
    ~Track(){av_packet_free(&packet);av_frame_free(&frame);avcodec_free_context(&codec);}
};
struct Bank { std::array<std::unique_ptr<Track>,6> tracks; };
inline uint16_t read16(const uint8_t *p){ return uint16_t(p[0]) | uint16_t(p[1])<<8; }
inline uint32_t read32(const uint8_t *p){return uint32_t(read16(p))|uint32_t(read16(p+2))<<16;}
inline bool store(psprecomp::GuestMemory &m,uint32_t a,uint32_t v){
    if(!a)return true;
    if(!m.contains(a,4))return false;
    m.store32(a,v);return true;
}
inline std::unique_ptr<Track> open(psprecomp::GuestMemory &m,uint32_t addr,uint32_t size){
    if(size<44 || !m.contains(addr,size))return {};
    const auto *p=m.raw_pointer(addr,size);
    DataChunk chunk;
    if(!riff_data_chunk(p,size,chunk)){std::printf("[ATRAC] invalid RIFF/WAVE header size=%u\n",size);atrac_report("bad-header",size,0,0);return {};}
    const uint8_t *fmt=nullptr;uint32_t fmtlen=0,dataoff=0,datalen=0,fact=0,loopstart=uint32_t(-1),loopend=uint32_t(-1);
    for(uint32_t off=12;off<=size-8;){
        const auto len=read32(p+off+4);
        if(!std::memcmp(p+off,"data",4)){dataoff=chunk.offset;datalen=chunk.declared;break;}
        if(len>size-off-8)return {};
        if(!std::memcmp(p+off,"fmt ",4)){fmt=p+off+8;fmtlen=len;}
        if(!std::memcmp(p+off,"fact",4)&&len>=4)fact=read32(p+off+8);
        if(!std::memcmp(p+off,"smpl",4)&&len>=60&&read32(p+off+8+28)>0){
            loopstart=read32(p+off+8+44);loopend=read32(p+off+8+48);
        }
        if(uint64_t(off)+8u+len+(len&1u)>size)break;
        off+=8+len+(len&1u);
    }
    if(!fmt||fmtlen<16||!datalen)return {};
    auto t=std::make_unique<Track>();
    const auto tag=read16(fmt);
    const auto id=tag==0x0270?AV_CODEC_ID_ATRAC3:
      (tag==0xfffe && fmtlen>=40 && read32(fmt+24)==0xe923aabfu)?AV_CODEC_ID_ATRAC3P:AV_CODEC_ID_NONE;
    t->channels=read16(fmt+2);t->rate=read32(fmt+4);t->bitrate=read32(fmt+8)*8;
    t->block=read16(fmt+12);t->samples=id==AV_CODEC_ID_ATRAC3?1024:2048;
    std::printf("[ATRAC] RIFF tag=%04x fmt=%u block=%u total=%u present=%u\n",tag,fmtlen,t->block,datalen,chunk.present);
    if(id==AV_CODEC_ID_NONE || t->channels<1 || t->channels>2 || t->rate<8000 ||
        t->rate>48000 || !t->block || t->block>8192 || datalen<t->block || size-dataoff<t->block){
        atrac_report("format-rejected",tag,fmtlen,fmtlen>=40?read32(fmt+24):0);
        atrac_report("format-parameters",t->channels,t->rate,t->block);
        return {};
    }
    const auto *decoder=avcodec_find_decoder(id);
    if(!decoder){atrac_report("decoder-not-found",static_cast<uint32_t>(id),0,0);return {};}
    t->codec=avcodec_alloc_context3(decoder);t->frame=av_frame_alloc();t->packet=av_packet_alloc();
    if(!t->codec||!t->frame||!t->packet){atrac_report("allocation-failed",t->block,t->rate,t->channels);return {};}
    t->codec->thread_count=1;t->codec->sample_rate=t->rate;t->codec->block_align=t->block;
    t->codec->bit_rate=t->bitrate;
    av_channel_layout_default(&t->codec->ch_layout,t->channels);
    if(id==AV_CODEC_ID_ATRAC3&&fmtlen>=18){
        const auto extra=std::min<uint32_t>(read16(fmt+16),fmtlen-18);
        if(extra){
            t->codec->extradata=static_cast<uint8_t*>(av_mallocz(extra+AV_INPUT_BUFFER_PADDING_SIZE));
            if(!t->codec->extradata)return {};
            std::memcpy(t->codec->extradata,fmt+18,extra);t->codec->extradata_size=extra;
        }
    }
    const int codec_error=avcodec_open2(t->codec,decoder,nullptr);
    if(codec_error<0){
        std::printf("[ATRAC] decoder init failed=%d\n",codec_error);
        if(auto *file=std::fopen("sdmc:/3ds/psp-iso/media-report.txt","a")){
            std::fprintf(file,"atrac=codec-open-failed code=%d block=%u rate=%u channels=%u\n",codec_error,t->block,t->rate,t->channels);
            std::fclose(file);
        }
        return {};
    }
    t->data=addr+dataoff;t->bytes=datalen;t->buffer=addr;t->buffer_size=size;t->data_offset=dataoff;
    t->window={datalen,size-dataoff,0,chunk.present,0};
    if(v578::enabled&&id==AV_CODEC_ID_ATRAC3P&&t->block==376&&t->channels==2){
        auto cache=std::unique_ptr<v578::Reader>(new(std::nothrow) v578::Reader{});
        if(cache&&cache->open(p,size,dataoff,datalen,t->block,t->channels,t->samples,v578::permits,sizeof(v578::permits)/sizeof(v578::permits[0])))t->cache578=std::move(cache);
    }
    const auto total=uint32_t(std::min<uint64_t>(uint64_t(datalen/t->block)*t->samples,0xffffffffu));
    t->end_sample=fact&&fact<=total?fact:total;
    if(loopstart<loopend&&loopend<t->end_sample){t->loop_start=loopstart;t->loop_end=loopend;}
    std::printf("[ATRAC] codec=%s channels=%u rate=%u block=%u bytes=%u\n",decoder->name,t->channels,t->rate,t->block,t->bytes);
    atrac_report("open",t->bytes,t->window.loaded,t->block);
    return t;
}
inline int decode_payload581(Track &t,const uint8_t*p,psprecomp::GuestMemory &m,uint32_t out) {
    if(!p)return -1;
    av_frame_unref(t.frame);
#ifdef PSP_MEDIA_V15
    if(t.packet->buf && t.packet->size==static_cast<int>(t.block)) {
        if(av_packet_make_writable(t.packet)<0)return -1;
    } else {
        av_packet_unref(t.packet);
        if(av_new_packet(t.packet,t.block)<0)return -1;
    }
#else
    av_packet_unref(t.packet);
    if(av_new_packet(t.packet,t.block)<0)return -1;
#endif
    std::memcpy(t.packet->data,p,t.block);
    if(avcodec_send_packet(t.codec,t.packet)<0||avcodec_receive_frame(t.codec,t.frame)<0)return -1;
    const auto n=t.frame->nb_samples;
    if(n<0||uint32_t(n)>t.samples||t.frame->ch_layout.nb_channels!=int(t.channels))return -1;
    if(out){
        auto *dst=m.raw_pointer(out,size_t(n)*t.channels*2);
        if(!dst)return -1;
        const auto fmt=t.frame->format;
        if(fmt!=AV_SAMPLE_FMT_FLTP&&fmt!=AV_SAMPLE_FMT_FLT&&fmt!=AV_SAMPLE_FMT_S16P&&fmt!=AV_SAMPLE_FMT_S16)return -1;
        for(int i=0;i<n;++i)for(unsigned ch=0;ch<t.channels;++ch){
            int16_t val{};
            if(fmt==AV_SAMPLE_FMT_FLTP||fmt==AV_SAMPLE_FMT_FLT){
                const float x=fmt==AV_SAMPLE_FMT_FLTP?reinterpret_cast<const float*>(t.frame->extended_data[ch])[i]:
                    reinterpret_cast<const float*>(t.frame->extended_data[0])[i*t.channels+ch];
                val=static_cast<int16_t>(std::isfinite(x)?std::clamp(x*32768.0f,-32768.0f,32767.0f):0.0f);
            }else val=fmt==AV_SAMPLE_FMT_S16P?reinterpret_cast<const int16_t*>(t.frame->extended_data[ch])[i]:
                reinterpret_cast<const int16_t*>(t.frame->extended_data[0])[i*t.channels+ch];
            t.nonzero_samples+=val!=0;
            const auto j=(i*t.channels+ch)*2;dst[j]=uint8_t(val);dst[j+1]=uint8_t(uint16_t(val)>>8);
        }
    }
    return n;
}
inline void finish_frame581(Track &t){
    t.window.consume(t.block);
    if(++t.decoded_frames==1||t.decoded_frames%256==0){
        atrac_report("decoded",t.decoded_frames,static_cast<uint32_t>(std::min<uint64_t>(t.nonzero_samples,0xffffffffu)),t.window.cursor);
    }
    if(t.loops&&t.loop_start!=uint32_t(-1)&&uint64_t(t.window.cursor/t.block)*t.samples>t.loop_end){
        if(t.loops>0)--t.loops;
        t.window.seek((t.loop_start/t.samples)*t.block);
        t.cache578.reset();t.cache_poison578=false;
        avcodec_flush_buffers(t.codec);
    }
}
inline int decode(Track &t,psprecomp::GuestMemory &m,uint32_t out){
    if(t.window.available()<t.block||t.cache_poison578)return -1;
    const auto*p=m.raw_pointer(t.data+(t.window.cursor-t.window.base),t.block);
    if(!p)return -1;
    if(t.cache578){
        const int n=t.cache578->hit(t.window.cursor,p,out?m.raw_pointer(out,size_t(t.samples)*t.channels*2):nullptr,t.nonzero_samples);
        if(n>=0){finish_frame581(t);return n;}
        const bool restored=t.cache578->recover([&](const uint8_t* packet){return decode_payload581(t,packet,m,0)>=0;});
        t.cache578.reset();if(!restored){t.cache_poison578=true;return -1;}
    }
    const int n=decode_payload581(t,p,m,out);if(n<0)return n;
    finish_frame581(t);return n;
}
}
inline void register_psp_atrac_hle(psprecomp::Runtime &runtime){
    using namespace atrac_detail;
    auto bank=std::make_shared<Bank>();
    if(auto*f=std::fopen("sdmc:/3ds/psp-iso/v639-apz.flag","rb")){
        v639::enabled=std::fgetc(f)=='P';std::fclose(f);
    }
    if(auto*f=std::fopen("sdmc:/3ds/psp-iso/v578-atrac-fast.flag","rb")){
        v578::enabled=std::fgetc(f)=='P';std::fclose(f);
    }
        if(v578::enabled){if(auto*f=std::fopen("sdmc:/3ds/psp-iso/v690-cache-prefetch.flag","rb")){
            const int c=std::fgetc(f);std::fclose(f);
            if(c=='P')v690::enabled=v690::worker.start();
        }}

    auto track=[bank](uint32_t i)->Track*{return i<bank->tracks.size()?bank->tracks[i].get():nullptr;};
    runtime.register_hle("sceAtrac3plus",0x7A20E7AFu,[bank](auto &rt,auto &ctx){
        auto t=open(rt.memory(),ctx.gpr[4],ctx.gpr[5]);
        if(!t){std::printf("[ATRAC] unsupported buffer size=%u\n",ctx.gpr[5]);atrac_report("open-failed",ctx.gpr[5],0,0);ctx.set_gpr(2,unknown_format);return;}
        for(unsigned i=0;i<bank->tracks.size();++i)if(!bank->tracks[i]){
            bank->tracks[i]=std::move(t);ctx.set_gpr(2,i);return;
        }
        ctx.set_gpr(2,no_id);
    });
    runtime.register_hle("sceAtrac3plus",0x61EB33F5u,[bank,track](auto &,auto &ctx){
        const auto i=ctx.gpr[4];if(!track(i)){ctx.set_gpr(2,bad_id);return;}
        bank->tracks[i].reset();ctx.set_gpr(2,0);
    });
    auto query=[&](uint32_t nid,auto value){
        runtime.register_hle("sceAtrac3plus",nid,[track,value](auto &rt,auto &ctx){
            auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
            ctx.set_gpr(2,store(rt.memory(),ctx.gpr[5],value(*t))?0:bad_data);
        });
    };
    query(0xD6A5F2F7u,[](Track &t){return t.samples;});
    query(0x36FAABFBu,[](Track &t){return t.window.available()>=t.block?t.samples:0;});
    query(0x31668BAAu,[](Track &t){return t.channels;});
    query(0xB3B5D042u,[](Track &t){return t.channels;});
    query(0x9AE849A7u,[](Track &t){return uint32_t(t.window.remaining_frames(t.block,t.loop_start!=uint32_t(-1),t.loops));});
    query(0xA554A158u,[](Track &t){return t.bitrate/1000;});
    query(0xE23E3A35u,[](Track &t){return t.window.cursor/t.block*t.samples;});
    runtime.register_hle("sceAtrac3plus",0xECA32A99u,[track](auto &,auto &ctx){ctx.set_gpr(2,track(ctx.gpr[4])?0:bad_id);});
    for(const uint32_t nid:{0x83E85EA0u,0x83BF7AFDu})
        runtime.register_hle("sceAtrac3plus",nid,[track](auto &,auto &ctx){ctx.set_gpr(2,track(ctx.gpr[4])?0x80630022u:bad_id);});
    runtime.register_hle("sceAtrac3plus",0x868120B5u,[track](auto &,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        if(t->loop_start==uint32_t(-1)){ctx.set_gpr(2,0x80630021u);return;}
        t->loops=static_cast<int32_t>(ctx.gpr[5]);ctx.set_gpr(2,0);
    });
    runtime.register_hle("sceAtrac3plus",0xA2BBA8BEu,[track](auto &rt,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        auto &m=rt.memory();ctx.set_gpr(2,store(m,ctx.gpr[5],t->end_sample)&&store(m,ctx.gpr[6],t->loop_start)&&store(m,ctx.gpr[7],t->loop_end)?0:bad_data);
    });
    runtime.register_hle("sceAtrac3plus",0xFAA4F89Bu,[track](auto &rt,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        auto &m=rt.memory();ctx.set_gpr(2,store(m,ctx.gpr[5],uint32_t(t->loops))&&
            store(m,ctx.gpr[6],t->loop_start!=uint32_t(-1))?0:bad_data);
    });
    query(0xE88F759Bu,[](Track &){return 0u;});
    runtime.register_hle("sceAtrac3plus",0x5D268707u,[track](auto &rt,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        auto &m=rt.memory();
        // Complete files must remain seekable, so only reclaim consumed bytes in streaming mode.
        if(t->window.total>t->window.capacity && t->window.space()==0 && t->window.available()<t->window.capacity){
            auto *data=m.raw_pointer(t->data,t->window.capacity);
            if(!t->window.compact(data)){ctx.set_gpr(2,bad_data);return;}
        }
        const auto offset=t->window.loaded-t->window.base;
        ctx.set_gpr(2,store(m,ctx.gpr[5],t->data+offset)&&
            store(m,ctx.gpr[6],t->window.space())&&store(m,ctx.gpr[7],t->data_offset+t->window.loaded)?0:bad_data);
    });
    runtime.register_hle("sceAtrac3plus",0x7DB31251u,[track](auto &,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        if(t->window.loaded==t->window.total){ctx.set_gpr(2,0x80630009u);return;}
        if(!t->window.append(ctx.gpr[5])){ctx.set_gpr(2,0x80630018u);return;}
        ctx.set_gpr(2,0);
    });
    runtime.register_hle("sceAtrac3plus",0x644E5607u,[track](auto &,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        if(ctx.gpr[5]>=t->end_sample){ctx.set_gpr(2,0x80630015u);return;}
        t->window.seek((ctx.gpr[5]/t->samples)*t->block);
        t->cache578.reset();t->cache_poison578=false;
        avcodec_flush_buffers(t->codec);ctx.set_gpr(2,0);
    });
    for(const uint32_t nid:{0x2DD3E298u,0xCA3CA3D2u})
        runtime.register_hle("sceAtrac3plus",nid,[track](auto &rt,auto &ctx){
            auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
            if(ctx.gpr[5]>=t->end_sample){ctx.set_gpr(2,0x80630015u);return;}
            auto &m=rt.memory();const auto a=ctx.gpr[6];
            if(!a||!m.contains(a,32)){ctx.set_gpr(2,bad_data);return;}
            m.zero(a,32);m.store32(a,t->buffer);m.store32(a+12,t->buffer_size);
            ctx.set_gpr(2,0);
        });
    runtime.register_hle("sceAtrac3plus",0x6A8C3CD5u,[track](auto &rt,auto &ctx){
        auto *t=track(ctx.gpr[4]);if(!t){ctx.set_gpr(2,bad_id);return;}
        auto &m=rt.memory();
        const auto remain=v21::atrac_remain_address(ctx.gpr);
        // Validate all outputs before advancing FFmpeg or the stream cursor.
        if(!v21::valid_word_output(m,ctx.gpr[6]) ||
           !v21::valid_word_output(m,ctx.gpr[7]) ||
           !v21::valid_word_output(m,remain) ||
           (ctx.gpr[5] && !m.contains(ctx.gpr[5],size_t(t->samples)*t->channels*2u))){
            if(++t->output_failures<=4 || (t->output_failures&(t->output_failures-1))==0)
                atrac_report("invalid-output",ctx.gpr[6],ctx.gpr[7],remain);
            ctx.set_gpr(2,bad_data);return;
        }
        if(t->window.available()<t->block){
            const bool end=t->window.finished(t->block);
            store(m,ctx.gpr[6],0);store(m,ctx.gpr[7],end);store(m,remain,0);
            ctx.set_gpr(2,end?finished:0x80630023u);return;
        }
        const int n=decode(*t,m,ctx.gpr[5]);
        if(n<0){
            if(++t->decode_failures<=4 || (t->decode_failures&(t->decode_failures-1))==0)
                atrac_report("decode-failed",t->window.cursor,t->window.available(),t->block);
            ctx.set_gpr(2,bad_data);return;
        }
        const bool end=t->window.finished(t->block);
        if(!store(m,ctx.gpr[6],n)||!store(m,ctx.gpr[7],end)||!store(m,remain,uint32_t(t->window.remaining_frames(t->block,t->loop_start!=uint32_t(-1),t->loops)))){
            ctx.set_gpr(2,bad_data);return;
        }
        ctx.set_gpr(2,0);
    });
}
}



