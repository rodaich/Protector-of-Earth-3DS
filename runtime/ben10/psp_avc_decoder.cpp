#include "psp_avc_decoder.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/hle/mpeg.hpp"
#include "psprecomp/guest_memory.hpp"
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/pixfmt.h>
}
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
namespace ben10 {
namespace {
class AvcDecoder final : public p3p3ds::hle::MpegDecoder {
    AVCodecContext *codec_{};
    AVFrame *frame_{};
    AVPacket *packet_{};
    p3p3ds::hle::BlankMpegDecoder audio_;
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
        for(unsigned y=0;y<272u;++y){
            const auto addr=dest+y*stride*bpp;
            auto *out=mem.raw_pointer(addr,480u*bpp);
            if(!out)return false;
            const auto sy=static_cast<unsigned>(static_cast<std::uint64_t>(y)*frame_->height/272u);
            const auto *yp=frame_->data[0]+static_cast<std::ptrdiff_t>(sy)*frame_->linesize[0];
            const auto *up=frame_->data[1]+static_cast<std::ptrdiff_t>(sy/2u)*frame_->linesize[1];
            const auto *vp=frame_->data[2]+static_cast<std::ptrdiff_t>(sy/2u)*frame_->linesize[2];
            for(unsigned x=0;x<480u;++x){
                const auto sx=static_cast<unsigned>(static_cast<std::uint64_t>(x)*frame_->width/480u);
                const int u=static_cast<int>(up[sx/2u])-128,v=static_cast<int>(vp[sx/2u])-128;
                const int l=full?static_cast<int>(yp[sx])*256:std::max(0,static_cast<int>(yp[sx])-16)*298;
                const auto r=clip((l+(full?359:409)*v+128)>>8);
                const auto g=clip((l-(full?88:100)*u-(full?183:208)*v+128)>>8);
                const auto b=clip((l+(full?454:516)*u+128)>>8);
                if(bpp==4u){out[4*x]=r;out[4*x+1]=g;out[4*x+2]=b;out[4*x+3]=255;}
                else {
                    const std::uint16_t p=fmt==0u?((r>>3)|((g>>2)<<5)|((b>>3)<<11)):
                        fmt==1u?((r>>3)|((g>>3)<<5)|((b>>3)<<10)|0x8000u):
                        ((r>>4)|((g>>4)<<4)|((b>>4)<<8)|0xf000u);
                    out[2*x]=static_cast<std::uint8_t>(p);out[2*x+1]=static_cast<std::uint8_t>(p>>8);
                }
            }
            mem.notify_vram_write(addr,480u*bpp);
        }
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
        // Audio is a separate codec; retain the existing timed silent output
        // until ATRAC3plus support is wired in and verified.
        audio_.decode_audio(au,mem,dest);
    }
};
}
bool install_psp_avc_decoder(p3p3ds::KernelState &kernel) {
    auto decoder=std::make_unique<AvcDecoder>();
    if(!decoder->ready())return false;
    kernel.mpeg().decoder=std::move(decoder);
    std::printf("[AVC] libavcodec H264 enabled (single decoder thread)\n");
    return true;
}
}
