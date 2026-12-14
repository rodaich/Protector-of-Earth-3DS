#pragma once
// Deliberately independent of the SDK; host and ARM use the same reader.
// No game data is embedded. Index is bounded and native pixels are read on demand.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace ben10::v32 {
using Key = std::array<std::uint64_t,9>; // content hash, format, CLUT fmt, swizzled, w,h,stride, CLUT mode/hash
constexpr std::uint32_t MaxEntries=2048, MaxFile=128u<<20, MaxCapture=64u<<20;
constexpr std::uint32_t EntryBytes=84, HeaderBytes=12;
inline std::uint32_t le32(const unsigned char* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
inline std::uint64_t le64(const unsigned char* p) { return le32(p)|(std::uint64_t(le32(p+4))<<32); }
inline void put32(unsigned char* p,std::uint32_t v) { for(unsigned i=0;i<4;++i)p[i]=static_cast<unsigned char>(v>>(8*i)); }
inline void put64(unsigned char* p,std::uint64_t v) { put32(p,std::uint32_t(v));put32(p+4,std::uint32_t(v>>32)); }
inline bool dim(std::uint64_t n) { return n && n<=512 && !(n&(n-1)); }
inline bool valid(const Key& k) { return k[1]<=10 && k[2]<=3 && k[3]<=1 && dim(k[4]) && dim(k[5]) && k[6]<=65535 && (k[1]>=4 || (!k[7]&&!k[8])); }
inline unsigned width(const Key& k) { return std::max(8u,static_cast<unsigned>(k[4])); }
inline unsigned height(const Key& k) { return std::max(8u,static_cast<unsigned>(k[5])); }
inline unsigned format(const Key& k) {
    auto f=k[1]<=2?k[1]:k[1]<=7?k[2]:3u;
    return f==0?3u:f==1?2u:f==2?4u:0u; // GPU_TEXCOLOR
}
inline unsigned raw_bytes(const Key& k) { return valid(k)?unsigned(k[4]*k[5]*4):0; }
inline unsigned native_bytes(const Key& k) { return valid(k)?width(k)*height(k)*(format(k)==0?4:2):0; }
inline std::uint32_t checksum(const void* data,std::size_t n) {
    // FNV32 integrity check, not authentication. Content identity is the GE hash plus descriptor.
    const auto* p=static_cast<const unsigned char*>(data);
    std::uint32_t h=2166136261u; while(n--) h=(h^*p++)*16777619u; return h;
}
struct Entry { Key key; std::uint32_t offset,size,check; };
struct Stats { std::uint64_t hits{},misses{},bad_reads{},bytes{},captured{},capture_bytes{}; };
class Store {
    std::FILE* file_{};
    std::FILE* capture_{};
    std::vector<Entry> index_;
    std::vector<Key> seen_;
    std::uint32_t captured_bytes_=8;
public:
    Stats stats;
    Store()=default;
    Store(const Store&)=delete; Store& operator=(const Store&)=delete;
    ~Store(){ if(file_)std::fclose(file_); if(capture_)std::fclose(capture_); }
    bool open(const char* path) {
        if(file_){std::fclose(file_);file_=nullptr;} index_.clear();
        auto* f=std::fopen(path,"rb"); if(!f)return false;
        auto fail=[&](){std::fclose(f);index_.clear();return false;};
        if(std::fseek(f,0,SEEK_END))return fail();
        long length=std::ftell(f);
        if(length<12 || length>MaxFile || std::fseek(f,0,SEEK_SET))return fail();
        unsigned char h[HeaderBytes];
        if(std::fread(h,1,sizeof(h),f)!=sizeof(h)||std::memcmp(h,"P3NTEX01",8))return fail();
        const auto count=le32(h+8);
        if(count>MaxEntries||HeaderBytes+count*EntryBytes>static_cast<unsigned long>(length))return fail();
        index_.reserve(count);
        std::uint32_t end=HeaderBytes+count*EntryBytes;
        for(unsigned i=0;i<count;++i){
            unsigned char b[EntryBytes]; if(std::fread(b,1,sizeof(b),f)!=sizeof(b))return fail();
            Entry e{}; for(unsigned j=0;j<9;++j)e.key[j]=le64(b+j*8);
            e.offset=le32(b+72);e.size=le32(b+76);e.check=le32(b+80);
            if(!valid(e.key)||!e.size||e.size!=native_bytes(e.key)||e.offset!=end||
               e.offset>static_cast<unsigned long>(length)|| e.size>static_cast<unsigned long>(length)-e.offset||
               (!index_.empty()&&!(index_.back().key<e.key)))return fail();
            end=e.offset+e.size;index_.push_back(e);
        }
        if(end!=static_cast<unsigned long>(length))return fail();
        file_=f;return true;
    }
    std::size_t entries()const{return index_.size();}
    bool read(const Key& k,void* dest,std::size_t size){
        if(!file_)return false;
        auto i=std::lower_bound(index_.begin(),index_.end(),k,[](const Entry& e,const Key& needle){return e.key<needle;});
        if(i==index_.end()||i->key!=k||i->size!=size){++stats.misses;return false;}
        if(std::fseek(file_,i->offset,SEEK_SET)||std::fread(dest,1,size,file_)!=size||checksum(dest,size)!=i->check){
            ++stats.bad_reads;return false; // caller overwrites every byte on fallback
        }
        ++stats.hits;stats.bytes+=size;return true;
    }
    bool capture(const char* path){
        if(capture_)return false;
        // Preserve a prior local capture; move it before starting a new one.
        if(auto* previous=std::fopen(path,"rb")){std::fclose(previous);return false;}
        capture_=std::fopen(path,"wb"); if(!capture_)return false;
        if(std::fwrite("P3NTRAW1",1,8,capture_)!=8){std::fclose(capture_);capture_=nullptr;return false;}
        return true;
    }
    void record(const Key& k,const std::uint32_t* rgba,std::size_t count){
        if(!capture_||!valid(k)||count!=k[4]*k[5]||seen_.size()>=MaxEntries)return;
        const unsigned size=raw_bytes(k);
        if(size+80>MaxCapture-captured_bytes_||std::find(seen_.begin(),seen_.end(),k)!=seen_.end())return;
        unsigned char h[80];for(unsigned j=0;j<9;++j)put64(h+j*8,k[j]);
        put32(h+72,size);put32(h+76,checksum(rgba,size));
        if(std::fwrite(h,1,sizeof(h),capture_)!=sizeof(h)||std::fwrite(rgba,1,size,capture_)!=size){
            std::fclose(capture_);capture_=nullptr;return;
        }
        seen_.push_back(k);captured_bytes_+=80+size;
        ++stats.captured;stats.capture_bytes+=size;
    }
    void finish_capture(){if(capture_){std::fclose(capture_);capture_=nullptr;}}
};
}
