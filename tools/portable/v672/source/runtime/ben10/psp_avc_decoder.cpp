#include "psp_avc_decoder.hpp"
#include "psp_media_v15.hpp"
#include "psp_avc_native_rows_v670.hpp"
#include "psp_atrac_stream.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/hle/mpeg.hpp"
#include "psprecomp/guest_memory.hpp"
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/pixfmt.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
}
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <memory>
namespace ben10 {
namespace {
class AvcDecoder final : public p3p3ds::hle::MpegDecoder {
    AVCodecContext *codec_{};
    AVFrame *frame_{};
    AVPacket *packet_{};
    AVCodecContext *audio_codec_{};
    AVFrame *audio_frame_{};
    AVPacket *audio_packet_{};
    unsigned audio_block_{}, audio_errors_{};
    unsigned failed_audio_block_{}, audio_retry_cooldown_{};
    std::uint64_t audio_decoded_{}, audio_nonzero_{};
    std::int64_t last_audio_pts_{-1};
    void audio_report(const char *status,int code) {
        if(auto *f=std::fopen("sdmc:/3ds/psp-iso/media-report.txt","a")){
            std::fprintf(f,"mpeg_audio=%s code=%d decoded=%llu nonzero_samples=%llu\n",
                status,code,(unsigned long long)audio_decoded_,(unsigned long long)audio_nonzero_);
            std::fclose(f);
        }
    }
    bool configure_audio(unsigned block) {
        if(audio_codec_ && audio_block_==block)return true;
        // Do not allocate and reopen the same broken codec for every AU.
        // Reattempt after 120 AUs, or immediately when block size changes.
        if(failed_audio_block_==block && audio_retry_cooldown_) {
            --audio_retry_cooldown_;return false;
        }
        auto fail=[&](int code) {
            failed_audio_block_=block;audio_retry_cooldown_=120;
            audio_report("configure-failed",code);
            return false;
        };
        avcodec_free_context(&audio_codec_);
        const auto *decoder=avcodec_find_decoder(AV_CODEC_ID_ATRAC3P);
        if(!decoder)return fail(AVERROR_DECODER_NOT_FOUND);
        audio_codec_=avcodec_alloc_context3(decoder);
        if(!audio_frame_)audio_frame_=av_frame_alloc();
        if(!audio_packet_)audio_packet_=av_packet_alloc();
        if(!audio_codec_||!audio_frame_||!audio_packet_){avcodec_free_context(&audio_codec_);return fail(AVERROR(ENOMEM));}
        audio_codec_->thread_count=1;
        audio_codec_->sample_rate=44100;
        audio_codec_->block_align=block;
        av_channel_layout_default(&audio_codec_->ch_layout,2);
        const auto rc=avcodec_open2(audio_codec_,decoder,nullptr);
        if(rc<0){avcodec_free_context(&audio_codec_);return fail(rc);}
        failed_audio_block_=audio_retry_cooldown_=0;
        audio_block_=block;last_audio_pts_=-1;return true;
    }
    void audio_error(const char *status,int code) {
        if(audio_errors_++<16)audio_report(status,code);
    }
    unsigned errors_{};
    std::uint64_t decoded_{};
    static constexpr unsigned max_packet=2u*1024u*1024u;
    static std::uint8_t clip(int v) { return static_cast<std::uint8_t>(std::clamp(v,0,255)); }
    void error(const char *operation,int code) {
        if(errors_++<8)std::printf("[AVC] %s error=%d\n",operation,code);
    }
    bool write_frame(psprecomp::GuestMemory &mem,std::uint32_t dest,std::uint32_t stride,std::uint32_t fmt) {
        if(!dest || stride<480u || stride>2048u || fmt>3u ||
            frame_->width<=0 || frame_->height<=0 || frame_->width>640 || frame_->height>480 ||
            (frame_->format!=AV_PIX_FMT_YUV420P && frame_->format!=AV_PIX_FMT_YUVJ420P))return false;
        const unsigned bpp=fmt==3u?4u:2u;
        const std::uint64_t span=static_cast<std::uint64_t>(stride)*272u*bpp;
        if(!mem.contains(dest,static_cast<std::size_t>(span)))return false;
        const bool full=frame_->color_range==AVCOL_RANGE_JPEG || frame_->format==AV_PIX_FMT_YUVJ420P;
        // Map horizontal samples once per frame. With validated dimensions
        // all products fit 32 bits; the original 64-bit division per pixel
        // is unnecessary on ARM11.
        const bool native670=media_v670::mode&&!media_v670::revoked&&frame_->width==480&&frame_->height==272;
        std::array<unsigned,480> source_x{};
        if(!native670||media_v670::mode!=2)for(unsigned x=0;x<480u;++x)source_x[x]=x*static_cast<unsigned>(frame_->width)/480u;
        for(unsigned y=0;y<272u;++y){
            const auto addr=dest+y*stride*bpp;
            auto *out=mem.raw_pointer(addr,480u*bpp);
            if(!out)return false;
            const auto sy=y*static_cast<unsigned>(frame_->height)/272u;
            const auto *yp=frame_->data[0]+static_cast<std::ptrdiff_t>(sy)*frame_->linesize[0];
            const auto *up=frame_->data[1]+static_cast<std::ptrdiff_t>(sy/2u)*frame_->linesize[1];
            const auto *vp=frame_->data[2]+static_cast<std::ptrdiff_t>(sy/2u)*frame_->linesize[2];
            if(native670&&media_v670::mode==2){
                media_v670::row(full,fmt,yp,up,vp,out);++media_v670::rows;
                mem.notify_vram_write(addr,480u*bpp);continue;
            }
#ifdef PSP_MEDIA_V15
            unsigned last_chroma=UINT32_MAX;
            media_v15::Chroma coeff{};
#endif
            for(unsigned x=0;x<480u;++x){
                const auto sx=source_x[x];
                const int u=static_cast<int>(up[sx/2u])-128,v=static_cast<int>(vp[sx/2u])-128;
                const int l=full?static_cast<int>(yp[sx])*256:std::max(0,static_cast<int>(yp[sx])-16)*298;
#ifdef PSP_MEDIA_V15
                if(last_chroma!=sx/2u) {
                    last_chroma=sx/2u;
                    coeff=media_v15::chroma(u,v,full);
                }
                const auto r=media_v15::channel(l,coeff.r);
                const auto g=media_v15::channel(l,coeff.g);
                const auto b=media_v15::channel(l,coeff.b);
#else
                const auto r=clip((l+(full?359:409)*v+128)>>8);
                const auto g=clip((l-(full?88:100)*u-(full?183:208)*v+128)>>8);
                const auto b=clip((l+(full?454:516)*u+128)>>8);
#endif
                if(bpp==4u){out[4*x]=r;out[4*x+1]=g;out[4*x+2]=b;out[4*x+3]=255;}
                else {
                    const std::uint16_t p=fmt==0u?((r>>3)|((g>>2)<<5)|((b>>3)<<11)):
                        fmt==1u?((r>>3)|((g>>3)<<5)|((b>>3)<<10)|0x8000u):
                        ((r>>4)|((g>>4)<<4)|((b>>4)<<8)|0xf000u);
                    out[2*x]=static_cast<std::uint8_t>(p);out[2*x+1]=static_cast<std::uint8_t>(p>>8);
                }
            }
            if(native670&&media_v670::mode==1){
                std::array<std::uint8_t,1920> check{};
                media_v670::row(full,fmt,yp,up,vp,check.data());
                ++media_v670::rows;++media_v670::audited;
                if(std::memcmp(check.data(),out,480u*bpp)!=0){++media_v670::failures;media_v670::revoked=true;}
            }
            mem.notify_vram_write(addr,480u*bpp);
        }
        media_v15::video_frames.fetch_add(1,std::memory_order_relaxed);
        if(++decoded_==1u || decoded_%60u==0u)
            std::printf("[AVC] decoded=%llu resolution=%dx%d\n",(unsigned long long)decoded_,frame_->width,frame_->height);
        return true;
    }
public:
    AvcDecoder() {
        const AVCodec *decoder=avcodec_find_decoder(AV_CODEC_ID_H264);
        if(!decoder)return;
        codec_=avcodec_alloc_context3(decoder);
        frame_=av_frame_alloc();packet_=av_packet_alloc();
        if(!codec_||!frame_||!packet_)return;
        codec_->thread_count=1;
        codec_->max_pixels=640*480;
        if(avcodec_open2(codec_,decoder,nullptr)<0)avcodec_free_context(&codec_);
    }
    ~AvcDecoder() override {
        av_packet_free(&packet_);av_frame_free(&frame_);avcodec_free_context(&codec_);
        av_packet_free(&audio_packet_);av_frame_free(&audio_frame_);avcodec_free_context(&audio_codec_);
    }
    bool ready() const {return codec_&&frame_&&packet_;}
    bool decode_video(const p3p3ds::hle::MpegAccessUnit &au,psprecomp::GuestMemory &mem,
        std::uint32_t dest,std::uint32_t stride,std::uint32_t format) override {
        if(!ready()||au.data.empty()||au.data.size()>max_packet)return false;
        // The HLE submits the first AU with dest=0: feed SPS/PPS and prime
        // the real decoder without reporting a guest picture prematurely.
        if(!dest){avcodec_flush_buffers(codec_);av_frame_unref(frame_);}
        av_packet_unref(packet_);
        const int allocated=av_new_packet(packet_,static_cast<int>(au.data.size()));
        if(allocated<0){error("packet allocation",allocated);return false;}
        std::memcpy(packet_->data,au.data.data(),au.data.size());
        packet_->pts=au.pts;packet_->dts=au.dts;
        int result=avcodec_send_packet(codec_,packet_);
        if(result==AVERROR(EAGAIN)){
            av_frame_unref(frame_);
            const int received=avcodec_receive_frame(codec_,frame_);
            result=avcodec_send_packet(codec_,packet_);
            if(result<0){error("send",result);return false;}
            if(received>=0)return dest&&write_frame(mem,dest,stride,format);
        } else if(result<0){error("send",result);return false;}
        av_frame_unref(frame_);
        result=avcodec_receive_frame(codec_,frame_);
        if(result==AVERROR(EAGAIN)||result==AVERROR_EOF)return false;
        if(result<0){error("receive",result);return false;}
        return dest&&write_frame(mem,dest,stride,format);
    }
    void decode_audio(const p3p3ds::hle::MpegAccessUnit &au,psprecomp::GuestMemory &mem,std::uint32_t dest) override {
        // PSMF access units carry an eight-byte framing header before ATRAC3plus.
        constexpr unsigned pcm_bytes=2048u*2u*2u;
        auto *out=mem.raw_pointer(dest,pcm_bytes);
        if(!out)return;
        std::memset(out,0,pcm_bytes);
        const auto block=atrac_detail::psmf_atrac_payload(au.data.data(),au.data.size());
        if(!block){audio_error("header",-1);return;}
        if(!configure_audio(block))return; // error logged only on actual open attempts
        if(au.pts>=0 && last_audio_pts_>=0 && au.pts<last_audio_pts_)avcodec_flush_buffers(audio_codec_);
        if(au.pts>=0)last_audio_pts_=au.pts;
        av_frame_unref(audio_frame_);
#ifdef PSP_MEDIA_V15
        int rc;
        if(audio_packet_->buf && audio_packet_->size==static_cast<int>(block))
            rc=av_packet_make_writable(audio_packet_);
        else { av_packet_unref(audio_packet_); rc=av_new_packet(audio_packet_,static_cast<int>(block)); }
#else
        av_packet_unref(audio_packet_);
        int rc=av_new_packet(audio_packet_,static_cast<int>(block));
#endif
        if(rc<0){audio_error("allocate",rc);return;}
        std::memcpy(audio_packet_->data,au.data.data()+8,block);
        rc=avcodec_send_packet(audio_codec_,audio_packet_);
        if(rc<0){audio_error("send",rc);return;}
        rc=avcodec_receive_frame(audio_codec_,audio_frame_);
        if(rc<0){audio_error("receive",rc);return;}
        const int n=audio_frame_->nb_samples, channels=audio_frame_->ch_layout.nb_channels, fmt=audio_frame_->format;
        if(n<=0||n>2048||channels<1||channels>2||
            (fmt!=AV_SAMPLE_FMT_FLTP&&fmt!=AV_SAMPLE_FMT_FLT&&fmt!=AV_SAMPLE_FMT_S16P&&fmt!=AV_SAMPLE_FMT_S16)){
            audio_error("format",fmt);return;
        }
        for(int i=0;i<n;++i)for(int ch=0;ch<2;++ch){
            const auto src_ch=std::min(ch,channels-1);
            int16_t val=0;
            if(fmt==AV_SAMPLE_FMT_FLT||fmt==AV_SAMPLE_FMT_FLTP){
                const float x=fmt==AV_SAMPLE_FMT_FLTP?reinterpret_cast<const float*>(audio_frame_->extended_data[src_ch])[i]:
                    reinterpret_cast<const float*>(audio_frame_->extended_data[0])[i*channels+src_ch];
                val=static_cast<int16_t>(std::isfinite(x)?std::clamp(x*32768.f,-32768.f,32767.f):0.f);
            }else val=fmt==AV_SAMPLE_FMT_S16P?reinterpret_cast<const int16_t*>(audio_frame_->extended_data[src_ch])[i]:
                reinterpret_cast<const int16_t*>(audio_frame_->extended_data[0])[i*channels+src_ch];
            const unsigned at=(i*2+ch)*2;
            out[at]=uint8_t(val);out[at+1]=uint8_t(uint16_t(val)>>8);
            audio_nonzero_+=val!=0;
        }
        if(++audio_decoded_==1||audio_decoded_%60==0)audio_report("decoded",0);
    }
};
}
bool install_psp_avc_decoder(p3p3ds::KernelState &kernel) {
    if(auto *f=std::fopen("sdmc:/3ds/psp-iso/media-report.txt","a")) {
        std::fprintf(f,"codec_available h264=%d atrac3=%d atrac3plus=%d\n",
            avcodec_find_decoder(AV_CODEC_ID_H264)!=nullptr,
            avcodec_find_decoder(AV_CODEC_ID_ATRAC3)!=nullptr,
            avcodec_find_decoder(AV_CODEC_ID_ATRAC3P)!=nullptr);
        std::fclose(f);
    }
    auto decoder=std::make_unique<AvcDecoder>();
    if(!decoder->ready())return false;
    kernel.mpeg().decoder=std::move(decoder);
    std::printf("[AVC] libavcodec H264 enabled (single decoder thread)\n");
    return true;
}
}



