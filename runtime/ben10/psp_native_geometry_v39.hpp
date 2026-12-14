#pragma once
// Generic, locally captured, exact prepared vertex bank. No embedded assets.
#include "psp_gpu_geometry_v35.hpp"
#include <cstdio>
#include <string_view>
#include <vector>
#include <unordered_set>
#include <tuple>
#include <limits>
#include <new>
namespace psp::v39 {
constexpr std::uint32_t geometry_limit=2u<<20, raw_limit=16u<<10, vertex_limit=256, entry_limit=4096;
struct GeometryKey {
    v35::Key guest{};
    std::uint32_t stride{};
    auto tuple()const {return std::make_tuple(guest.address,guest.vtype,guest.count,guest.material,guest.size,stride);}
    bool operator==(const GeometryKey& b)const{return tuple()==b.tuple();}
    bool operator<(const GeometryKey& b)const{return tuple()<b.tuple();}
    bool valid()const{return guest.count&&guest.count<=vertex_limit&&guest.size&&guest.size<=raw_limit&&(stride==36||stride==68);}
    std::uint32_t output_size()const{return guest.count*stride;}
};
inline std::uint32_t checksum(const std::uint8_t* p,std::size_t n) {
    std::uint32_t h=2166136261u;
    for(std::size_t i=0;i<n;++i)h=(h^p[i])*16777619u;
    return h;
}
inline std::uint32_t read32(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
inline void write32(std::uint8_t* p,std::uint32_t n){for(unsigned i=0;i<4;++i)p[i]=static_cast<std::uint8_t>(n>>(i*8));}
inline constexpr std::size_t header_size=72, record_size=32;
struct GeometryStats {std::uint64_t hits{},misses{},bytes_reused{},captured{},capture_bytes{};std::uint32_t entries{},resident_bytes{};};
class NativeGeometry {
    struct Record {GeometryKey key;std::uint32_t raw_at{},out_at{};};
    std::vector<std::uint8_t> bytes_;
    std::vector<Record> records_;
    std::unordered_set<std::uint64_t> seen_; // capture-only dedup; collisions merely skip possible cache entries
    std::FILE* capture_{};
    std::uint32_t captured_bytes_{};
    GeometryStats stats_{};
    static bool digest_ok(std::string_view digest){return digest.size()==64&&digest.find_first_not_of("0123456789abcdef")==std::string_view::npos;}
public:
    NativeGeometry()=default;
    NativeGeometry(const NativeGeometry&)=delete;
    NativeGeometry& operator=(const NativeGeometry&)=delete;
    ~NativeGeometry(){finish();}
    bool active()const{return capture_||!records_.empty();}
    bool capturing()const{return capture_!=nullptr;}
    const GeometryStats& stats()const{return stats_;}
    void finish(){if(capture_){std::fclose(capture_);capture_=nullptr;}seen_.clear();}
    bool capture(const char* path,std::string_view digest) {
        if(capture_||!digest_ok(digest))return false;
        if(auto* exists=std::fopen(path,"rb")){std::fclose(exists);return false;}
        auto* f=std::fopen(path,"wb");
        if(!f)return false;
        if(std::fwrite("P3GRAW39",1,8,f)!=8||std::fwrite(digest.data(),1,64,f)!=64){std::fclose(f);return false;}
        capture_=f;captured_bytes_=header_size;return true;
    }
    bool load(const char* path,std::string_view digest,std::size_t budget=geometry_limit) {
        records_.clear();bytes_.clear();stats_.entries=stats_.resident_bytes=0;
        if(!digest_ok(digest)||budget<header_size)return false;
        auto* f=std::fopen(path,"rb");if(!f)return false;
        struct Close{std::FILE* f;~Close(){std::fclose(f);}} close{f};
        if(std::fseek(f,0,SEEK_END))return false;
        const long length=std::ftell(f);
        if(length<long(header_size+record_size)||length>long(std::min<std::size_t>(geometry_limit,budget))||std::fseek(f,0,SEEK_SET))return false;
        try {
            std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
            if(std::fread(bytes.data(),1,bytes.size(),f)!=bytes.size()||
               std::memcmp(bytes.data(),"P3GNAT39",8)||std::memcmp(bytes.data()+8,digest.data(),64))return false;
            std::vector<Record> records;
            std::size_t at=header_size;
            while(at<bytes.size()){
                if(bytes.size()-at<record_size||records.size()>=entry_limit)return false;
                const auto* p=bytes.data()+at;
                GeometryKey k{{read32(p),read32(p+4),read32(p+8),read32(p+12),read32(p+16)},read32(p+20)};
                if(!k.valid()||(!records.empty()&&k<records.back().key))return false;
                at+=record_size;
                const auto raw_n=k.guest.size,out_n=k.output_size();
                if(raw_n+out_n>bytes.size()-at||checksum(bytes.data()+at,raw_n)!=read32(p+24)||
                    checksum(bytes.data()+at+raw_n,out_n)!=read32(p+28))return false;
                records.push_back({k,static_cast<std::uint32_t>(at),static_cast<std::uint32_t>(at+raw_n)});
                at+=raw_n+out_n;
            }
            // Metadata is also counted against the caller's budget.
            if(bytes.size()+records.capacity()*sizeof(Record)>budget)return false;
            bytes_=std::move(bytes);records_=std::move(records);
            stats_.entries=static_cast<std::uint32_t>(records_.size());stats_.resident_bytes=static_cast<std::uint32_t>(bytes_.size()+records_.capacity()*sizeof(Record));
            return !records_.empty();
        }catch(const std::bad_alloc&){return false;}
    }
    bool lookup(const GeometryKey& k,const std::uint8_t* raw,std::uint8_t* out){
        if(records_.empty()||!raw||!k.valid())return false;
        auto it=std::lower_bound(records_.begin(),records_.end(),k,[](const Record& r,const GeometryKey& key){return r.key<key;});
        for(;it!=records_.end()&&it->key==k;++it){
            if(!std::memcmp(raw,bytes_.data()+it->raw_at,k.guest.size)){
                std::memcpy(out,bytes_.data()+it->out_at,k.output_size());++stats_.hits;stats_.bytes_reused+=k.output_size();return true;
            }
        }
        ++stats_.misses;return false;
    }
    void remember(const GeometryKey& k,const std::uint8_t* raw,const std::uint8_t* out){
        if(!capture_||!raw||!k.valid()||stats_.captured>=entry_limit)return;
        const auto total=record_size+k.guest.size+k.output_size();
        if(total>geometry_limit-captured_bytes_)return;
        const auto raw_hash=checksum(raw,k.guest.size);
        std::uint64_t fingerprint=raw_hash;
        for(auto v:{k.guest.address,k.guest.vtype,k.guest.count,k.guest.material,k.guest.size,k.stride})fingerprint=fingerprint*1099511628211ull^v;
        try{if(!seen_.insert(fingerprint).second)return;}catch(const std::bad_alloc&){finish();return;}
        std::array<std::uint8_t,record_size> h{};
        const std::uint32_t words[]={k.guest.address,k.guest.vtype,k.guest.count,k.guest.material,k.guest.size,k.stride,raw_hash,checksum(out,k.output_size())};
        for(unsigned i=0;i<8;++i)write32(h.data()+4*i,words[i]);
        if(std::fwrite(h.data(),1,h.size(),capture_)!=h.size()||std::fwrite(raw,1,k.guest.size,capture_)!=k.guest.size||
            std::fwrite(out,1,k.output_size(),capture_)!=k.output_size()){finish();return;}
        ++stats_.captured;captured_bytes_+=total;stats_.capture_bytes=captured_bytes_;
    }
};
}
