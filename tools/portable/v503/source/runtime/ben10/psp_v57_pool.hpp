#pragma once
#include "psp_equal_v58.hpp"
#include "psp_worker_equal_v338.hpp"
#include "psp_gpu_geometry_v35.hpp"
#include "psp_geometry_admission_v489.hpp"
namespace psp::v483 {
// Explicitly enabled only for the one GPU owner; no additional GPU memory.
inline bool enabled=false;
}
namespace psp::v38 {
constexpr std::uint32_t max_vertices=1024, max_raw=32768;
constexpr std::uint32_t raw_vertex_marker497=0x80000000u;
struct Stats {
    std::uint64_t candidates{}, hits{}, misses{}, blocked{}, bypasses{}, bytes_reused{}, bytes_written{};
    std::uint64_t too_large{}, raw_missing{};
    std::uint64_t proof_hits{},proof_bytes{},proof_checks{},proof_audits{},proof_failures{};
    std::uint64_t snapshot_hits{},snapshot_bytes{},snapshot_audits{},snapshot_audited_bytes{},snapshot_failures{};
    std::uint64_t overflow_resets{},retentions{},retained_entries{},retained_bytes{},moved_bytes{};
    std::uint64_t raw_hits497{},raw_writes497{},raw_bytes497{};
    std::uint64_t admission_queries{},admission_admitted{},admission_bypassed{},admission_active_submissions{},admission_transitions{};
};
class LargeGeometry {
    static constexpr unsigned first=v35::ResidentGeometry::used_end();
    struct Entry {v35::Key key; unsigned stride,src,dst,next,generation;std::uint64_t tokens[2];};
    std::array<Entry,768> entries{};
    std::array<unsigned,512> head{};
    std::array<std::uint8_t,640*1024> source{};
    unsigned count=0,used=0,top=first,dirty=v35::invalid;
    bool active=false,overflow=false,proof_disabled=false,snapshot_disabled=false;
    Stats s{};
    psp::v489::Admission admission_;
    psp::v489::Pressure pressure_;
    // Metadata is separate: the old entry/hash layout remains unchanged.
    std::array<std::uint32_t,768> recent{};
    std::array<std::uint8_t,768> uses{};
    std::uint32_t submission=0;
    static unsigned bucket_for(const v35::Key& k) noexcept {
        return ((k.address^(k.count*0x9e3779b9u)^k.vtype)*0x85ebca6bu)>>23;
    }
    void retain_after_fence(std::uint8_t* arena) noexcept {
        // All previous GPU work has completed. Compact selected hot records
        // in original insertion order; source/destination only move down.
        // Leave at least seven eighths of the arena and source space free for new scene geometry.
        const auto top_limit=first+(v35::expanded_bytes-first)/8u;
        const auto source_limit=source.size()/8u;
        unsigned write=0,new_used=0,new_top=first;
        head.fill(0);
        for(unsigned i=0;i<count;++i){
            auto e=entries[i];
            const bool is_raw=(e.key.vtype&raw_vertex_marker497)!=0u;
            const auto size=e.stride*e.key.count;
            const unsigned at=v35::align_up(new_top,e.stride);
            if(uses[i]<4u||submission-recent[i]>2u||
               write>=entries.size()/8u||at+size>top_limit||
               (!is_raw&&new_used+((e.key.size+3u)&~3u)>source_limit))continue;
            if(!is_raw&&new_used!=e.src){
                std::memmove(source.data()+new_used,source.data()+e.src,e.key.size);
                s.moved_bytes+=e.key.size;
            }
            if(at!=e.dst){
                std::memmove(arena+at,arena+e.dst,size);
                dirty=std::min(dirty,at);s.moved_bytes+=size;
            }
            e.src=is_raw?0u:new_used;e.dst=at;
            const auto bucket=bucket_for(e.key);
            e.next=head[bucket];entries[write]=e;head[bucket]=write+1;
            recent[write]=recent[i];uses[write]=1; ++write;
            if(!is_raw)new_used+=(e.key.size+3u)&~3u;new_top=at+size;
            ++s.retained_entries;s.retained_bytes+=size;
        }
        count=write;used=new_used;top=new_top;
        ++s.retentions;
    }
    psp::v338::Comparator worker338_;
public:
    void set_worker338(psp::v338::Mode mode)noexcept{worker338_.set(mode);}
    const psp::v338::Stats& worker338_stats()const noexcept{return worker338_.stats();}
    void begin_submission(std::uint8_t* arena=nullptr){
        // No index from the preceding submission is in flight at this fence.
        if(psp::v483::enabled)++submission;
        if(psp::v489::mode!=psp::v489::Mode::Off){
            admission_.begin_submission();
            pressure_.begin(s.candidates,s.misses+s.admission_bypassed,s.blocked);
            s.admission_active_submissions=pressure_.active_submissions;s.admission_transitions=pressure_.transitions;
        }
        if(overflow){
            ++s.overflow_resets;
            if(psp::v483::enabled&&arena)retain_after_fence(arena);
            else{head.fill(0);count=used=0;top=first;}
            overflow=false;
        }
        active=true;
    }
    template<class Decode>
    unsigned get(const v35::Key& k,const std::uint8_t* raw,std::uint8_t* arena,unsigned stride,Decode&& decode,std::uint32_t generation=0,std::uint64_t snapshot_token=0,bool snapshot_audit=false){
        ++s.candidates;
        if(!active||!k.size||k.count<=v35::max_vertices||!arena){++s.bypasses;return v35::invalid;}
        const bool is_raw=(k.vtype&raw_vertex_marker497)!=0u;
        if(k.size>max_raw||k.count>max_vertices||(!is_raw&&(stride!=36&&stride!=68))||
           (is_raw&&(stride<12||stride>68||(stride&3u)||k.size!=stride*k.count||generation||snapshot_token||snapshot_audit))){
            ++s.too_large;++s.bypasses;return v35::invalid;
        }
        if(!raw){++s.raw_missing;++s.bypasses;return v35::invalid;}
        const unsigned bucket=bucket_for(k);
        for(unsigned p=head[bucket];p;p=entries[p-1].next){
            auto& e=entries[p-1];
            if(e.stride!=stride || !(e.key==k))continue;
            const bool proof=!proof_disabled&&generation&&e.generation==generation;
            const bool snapshot_proof=!snapshot_disabled&&snapshot_token&&
                (snapshot_token==e.tokens[0]||snapshot_token==e.tokens[1]);
            bool equal;
            if(snapshot_proof&&!snapshot_audit){equal=true;++s.snapshot_hits;s.snapshot_bytes+=k.size;}
            else if(!snapshot_proof&&proof && (++s.proof_checks&63u)!=0u) {
                equal=true;++s.proof_hits;s.proof_bytes+=k.size;
            } else {
                if(proof)++s.proof_audits;
                const auto* cached_source=is_raw?arena+e.dst:source.data()+e.src;
                equal=worker338_.compare(cached_source,raw,k.size,[&]()noexcept{
                #ifdef PSP_V96_COMPARE_64
                return psp::v58::equal_large(cached_source,raw,k.size);
#else
                return psp::v58::equal(cached_source,raw,k.size);
#endif
                });
                if(snapshot_proof){++s.snapshot_audits;s.snapshot_audited_bytes+=k.size;if(!equal){snapshot_disabled=true;++s.snapshot_failures;}}
                if(proof&&!equal){proof_disabled=true;++s.proof_failures;}
            }
            if(equal){
                if(snapshot_token&&snapshot_token!=e.tokens[0]){e.tokens[1]=e.tokens[0];e.tokens[0]=snapshot_token;}
                if(psp::v483::enabled){recent[p-1]=submission;if(uses[p-1]!=255u)++uses[p-1];}
                if(is_raw)++s.raw_hits497;
                e.generation=generation;++s.hits;s.bytes_reused+=stride*k.count;return e.dst;
            }
        }
        if(psp::v489::mode==psp::v489::Mode::Force||
           (psp::v489::mode==psp::v489::Mode::Adaptive&&pressure_.active())){
            ++s.admission_queries;
            if(!admission_.admit(k,raw)){++s.admission_bypassed;++s.bypasses;return v35::invalid;}
            ++s.admission_admitted;
        }
        ++s.misses;
        const unsigned at=v35::align_up(top,stride), bytes=stride*k.count;
        const unsigned end_limit=is_raw?std::min<unsigned>(v35::expanded_bytes,stride*65536u):v35::expanded_bytes;
        if(count==entries.size()||(!is_raw&&used+k.size>source.size())||at+bytes>end_limit){
            ++s.blocked;overflow=true;return v35::invalid;
        }
        decode(arena+at);
        if(!is_raw)std::memcpy(source.data()+used,raw,k.size);
        else {++s.raw_writes497;s.raw_bytes497+=k.size;}
        entries[count]={k,stride,is_raw?0u:used,at,head[bucket],generation,{snapshot_token,0}};
        if(psp::v483::enabled){recent[count]=submission;uses[count]=1;}
        head[bucket]=++count;if(!is_raw)used+=(k.size+3u)&~3u;top=at+bytes;
        dirty=std::min(dirty,at);s.bytes_written+=bytes;return at;
    }
    template<class Flush>void flush_dirty(Flush&& flush){
        if(dirty!=v35::invalid)flush(dirty,top-dirty);
        dirty=v35::invalid;
    }
    const Stats& stats()const noexcept{return s;}
};
}
