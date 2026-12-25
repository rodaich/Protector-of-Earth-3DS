#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace ben10::atrac_detail {
// Window in guest RAM, with offsets relative to the RIFF data chunk.
struct StreamWindow {
    uint32_t total{}, capacity{}, base{}, loaded{}, cursor{};
    uint32_t available() const { return cursor>=base && cursor<=loaded ? loaded-cursor : 0; }
    uint32_t space() const { return std::min(capacity-(loaded-base),total-loaded); }
    bool finished(uint32_t block) const { return total-cursor<block; }
    bool consume(uint32_t n) {
        if(n>available())return false;
        cursor+=n;return true;
    }
    bool append(uint32_t n) {
        if(n>space())return false;
        loaded+=n;return true;
    }
    // Move only unread data; absolute file offsets are unchanged.
    bool compact(uint8_t *data) {
        if(cursor<base||cursor>loaded||loaded-base>capacity||!data)return false;
        if(cursor!=base)std::memmove(data,data+(cursor-base),available());
        base=cursor;return true;
    }
    bool seek(uint32_t pos) {
        if(pos>total)return false;
        if(pos<base||pos>loaded)base=loaded=pos;
        cursor=pos; return true;
    }
    // PSP ATRAC API uses negative sentinels to say no further stream refill
    // is required. This is independent of the final-frame finish flag.
    int remaining_frames(uint32_t block, bool has_loop=false, int loop_count=0) const {
        if(!block)return 0;
        if(loaded==total){
            if(base==0 && total<=capacity)return -1; // entire file in memory
            if(!has_loop)return -2; // non-looped stream, final bytes present
            if(loop_count==0)return -3; // finite loop exhausted, final bytes present
        }
        return static_cast<int>(available()/block);
    }
};
inline uint32_t psmf_atrac_payload(const uint8_t *p,size_t size) {
    if(!p||size<16||p[0]!=0x0f||p[1]!=0xd0)return 0;
    const uint32_t bytes=(((p[2]&3u)<<8)|p[3])*8u+8u;
    return size==size_t(bytes)+8u?bytes:0;
}
struct DataChunk { uint32_t offset{}, declared{}, present{}; };
inline bool riff_data_chunk(const uint8_t *p,uint32_t size,DataChunk &d) {
    if(!p||size<12||std::memcmp(p,"RIFF",4)||std::memcmp(p+8,"WAVE",4))return false;
    for(uint32_t off=12;off<=size-8;){
        const uint32_t len=uint32_t(p[off+4])|(uint32_t(p[off+5])<<8)|
          (uint32_t(p[off+6])<<16)|(uint32_t(p[off+7])<<24);
        if(!std::memcmp(p+off,"data",4)){
            if(!len||len>uint32_t(-1)-(off+8))return false;
            d={off+8,len,std::min(len,size-off-8)};return true;
        }
        const uint64_t next=uint64_t(off)+8+len+(len&1u);
        if(next>size)return false;
        off=static_cast<uint32_t>(next);
    }
    return false;
}
}
