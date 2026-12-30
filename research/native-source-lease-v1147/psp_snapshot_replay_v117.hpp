#pragma once
#include "psp_triple_copy_v832.hpp"
#include "psp_source_external_v1140.hpp"
#ifdef PSP_V395_OWNER_TIME
#include "psp_owner_time_v395.hpp"
#endif
#include "psp_ge_draw_footprint_v115.hpp"
#include "psp_ge_snapshot_binding_v114.hpp"
#ifdef PSP_V944_ATLAS_PARALLEL
#include "psp_parallel_atlas_v944.hpp"
#endif
#ifdef PSP_V943_ATLAS_EXTERNAL
#include "psp_external_atlas_v943.hpp"
#endif
#include "psp_ge_single_job_worker_v118.hpp"
#include "psp_ge_state_tape_v140.hpp"
#include "psp_snapshot_compare_v212.hpp"
#include "psp_snapshot_token_v256.hpp"
#include "psp_snapshot_burst_v365.hpp"
#ifdef PSP_V441_PARALLEL_BURST
#include "psp_parallel_burst_v441.hpp"
#ifdef PSP_V450_CORE3_COPY
#include "psp_core3_mode_v450.hpp"
#endif
#ifdef PSP_V443_BALANCED_BURST
#include "psp_parallel_burst_v443.hpp"
#endif
#endif
#include "psp_snapshot_unroll_v371.hpp"
#include "psp_snapshot_vfp_v367.hpp"
#ifdef PSP_V184_SPLIT_STATE
#include "psp_ge_split_state_v184.hpp"
#ifdef PSP_V224_VERSION_TAPE
#include "psp_ge_version_tape_v224.hpp"
#endif
#ifdef PSP_V246_PACKED_TAPE
#include "psp_ge_packed_dirty_v246.hpp"
#ifdef PSP_V250_GROUP_TAPE
#include "psp_ge_group_tape_v250.hpp"
#include "psp_group_hint_v340.hpp"
#endif
#endif
#endif
#include <exception>
#include <cstring>
#include "psprecomp/guest_memory.hpp"
#include <chrono>
#include <memory>
#include <stdexcept>
#include <vector>
namespace psp::v117 {
// First end-to-end snapshot path: collect a complete read-only GE list on
// the owner, seal exact planned bytes, replay on the existing direct PICA
// renderer on the SAME owner. This tests snapshot completeness and visual
// equivalence before a render worker can ever execute it.
class SnapshotReplayRenderer final:public p3p3ds::ge::GeRenderer {
    using GeRenderer=p3p3ds::ge::GeRenderer;
    using GuestMemory=psprecomp::GuestMemory;
    using GeRegisters=p3p3ds::ge::GeRegisters;
    using Prim=p3p3ds::ge::Prim;
    struct Draw {GeRegisters regs;Prim prim;std::uint32_t count,vertex,index;};
    using Tape=psp::v140::StateTape<GeRegisters>;
    struct CompactDraw{Tape::Ref ref;Prim prim;std::uint32_t count,vertex,index;};
#ifdef PSP_V184_SPLIT_STATE
#if defined(PSP_V250_GROUP_TAPE)
    using SplitTape=psp::v250::GroupTape<GeRegisters>;
#elif defined(PSP_V246_PACKED_TAPE)
    using SplitTape=psp::v246::PackedDirtyTape<GeRegisters>;
#elif defined(PSP_V224_VERSION_TAPE)
    using SplitTape=psp::v224::VersionTape<GeRegisters>;
#else
    using SplitTape=psp::v184::SplitTailTape<GeRegisters>;
#endif
    struct SplitDraw{SplitTape::Ref ref;Prim prim;std::uint32_t count,vertex,index;};
#endif
    enum class Fence:unsigned {EmptySync,GuestDrain,VramWrite,Stats,NextJob,Fallback,DirectDraw,DirectTransfer,Count};
    struct FenceSample {std::uint64_t count{},ready{},gap_ns{},wait_ns{},work_ns{};};
    struct Job {
        std::vector<Draw> items;
        std::vector<CompactDraw> compact_items;
        Tape tape;
#ifdef PSP_V184_SPLIT_STATE
        std::vector<SplitDraw> split_items;
        SplitTape split_tape;
#endif
        std::unique_ptr<psp::v113::ReadSnapshot> snapshot;
        psp::v256::Table tokens256;bool token_audit256{},token_geometry257{};std::uint64_t local_token370{};
        GuestMemory* memory{};
        std::uint64_t work_ns{},submitted_ns{};
        bool combat{},range_cursor{};
        // Copy-only job is joined before the owner can resume guest execution.
        psp::v113::ReadSnapshot* copy_target{};
        std::size_t copy_begin{},copy_end{};
        bool copy_ok{},copy_raw{};
    };
    static constexpr unsigned MaxDraws=1024;
    std::unique_ptr<GeRenderer> inner_;
    psp::v118::SingleJobWorker<Job> worker_;
    psp::v118::SingleJobWorker<Job> copy_worker339_;
    std::unique_ptr<psp::v113::ReadSnapshot> plan_,spare_;
    psp::v256::Table prior256_,current256_,spare256_;psp::v256::Sequence seq256_;
    bool tokens_enabled256_{},tokens_audit256_{},token_geometry257_{},fast_equal262_{};unsigned local_mode370_{};
    std::unique_ptr<Job> copy_spare_;
    std::function<bool(void(*)(void*)noexcept,void*)> audio_submit342_;
    std::function<void()> audio_wait342_;
    std::function<bool(void(*)(void*)noexcept,void*)> aux_submit832_;
    std::function<void()> aux_wait832_;

    struct AudioCopy342 {psp::v113::ReadSnapshot* plan{};GuestMemory* memory{};std::size_t begin{},end{};bool raw{},ok{};std::uint64_t work_ns{};
#ifdef PSP_V441_PARALLEL_BURST
        bool burst441{},audit441{};psp::v441::Local copy441{};
#endif
    };
    std::vector<Draw> records_;
    std::vector<CompactDraw> compact_records_;
    Tape tape_;
#ifdef PSP_V184_SPLIT_STATE
    std::vector<SplitDraw> split_records_;
    SplitTape split_tape_;
#if defined(PSP_V250_GROUP_TAPE)
    bool group_fast336_{};
#endif
    bool split_state_{},split_audit_{};
#endif
    GuestMemory* memory_{};
    bool enabled_{},fallback_{},async_finish_permitted_{},combat_{},defer_pump_exit_{},aligned_copy_{},owner_profile_{};
    std::uint64_t plan_started_ns_{};
    std::function<bool(std::uint32_t)> framebuffer_current_;
    psp::v115::IndexRanges136 index_memo_;
    psp::v115::Footprints144 footprint_cache_;
    psp::v325::LayoutCache layout325_;bool layout_enabled325_{},span_enabled326_{};
    psp::v255::CoverProof cover255_;bool cover_enabled255_{};
    bool cache_footprints_{},range_cursor_{},parallel_seal_{},raw_copy_{},deferred328_{};
    unsigned premerge_depth335_{};
    bool memo_indices_{},compact_state_{},fast_index254_{};
    psp::v212::Mode compare_copy_=psp::v212::Mode::Off;
    static std::uint64_t now_ns(){
        return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    [[nodiscard]] std::size_t record_count()const noexcept{
#ifdef PSP_V184_SPLIT_STATE
        return records_.size()+compact_records_.size()+split_records_.size();
#else
        return records_.size()+compact_records_.size();
#endif
    }
#ifdef PSP_V184_SPLIT_STATE
    void replay_split_draws(GuestMemory& mem,const std::vector<SplitDraw>& items,const SplitTape& tape){
        if(items.empty())return;
        GeRegisters state{};std::uint32_t last=0;bool first=true;
#if defined(PSP_V250_GROUP_TAPE)
        if(psp::v340::enabled.load(std::memory_order_acquire)){
            std::uint32_t ordinal=0;
            for(const auto& d:items){
                if(!tape.apply(d.ref,state,last,first))throw std::runtime_error("Invalid exact GE split state");
                psp::v340::Scope hint(&tape,++ordinal,d.ref.tail_mask);
                inner_->draw(mem,state,d.prim,d.count,d.vertex,d.index);
            }
            return;
        }
#endif
        for(const auto& d:items){
            if(!tape.apply(d.ref,state,last,first))throw std::runtime_error("Invalid exact GE split state");
            inner_->draw(mem,state,d.prim,d.count,d.vertex,d.index);
        }
    }
#endif
    void replay_draws(GuestMemory& mem,const std::vector<Draw>& items,const std::vector<CompactDraw>& compact,const Tape& tape){
        for(const auto& d:items)inner_->draw(mem,d.regs,d.prim,d.count,d.vertex,d.index);
        if(!compact.empty()){
            GeRegisters state{};std::size_t cursor=0;bool first=true;
            for(const auto& d:compact){
                if(!tape.apply(d.ref,state,first,cursor))throw std::runtime_error("Invalid exact GE state tape");
                first=false;inner_->draw(mem,state,d.prim,d.count,d.vertex,d.index);
            }
        }
    }
    static bool read_snapshot_bytes(const GuestMemory& mem,std::uint32_t address,
            std::size_t n,std::uint8_t* dst,bool raw){
        if(raw){
            if(const auto* src=mem.raw_pointer(address,n)){
                std::memcpy(dst,src,n);return true;
            }
        }
        mem.copy_out(address,{dst,n});return true;
    }
    void execute_snapshot(Job& job){
        const auto start=now_ns();
        if(job.copy_target){
            // No immutable read binding here: this is still the owner's
            // paused live RAM. Both threads only read guest memory.
            job.copy_ok=job.copy_target->copy_parallel_partition(job.copy_begin,job.copy_end,
                [&](auto a,auto n,auto out){
                    return read_snapshot_bytes(*job.memory,a,n,out,job.copy_raw);
                });
            job.work_ns=now_ns()-start;
            return;
        }
        psp::v114::Scope scope(job.memory,*job.snapshot,job.range_cursor);
        if(!scope.ok())throw std::runtime_error("Cannot bind validated GE snapshot");
        psp::v256::Scope token_scope256(job.memory,job.tokens256,job.token_audit256,job.token_geometry257,job.local_token370?job.snapshot.get():nullptr,job.local_token370);
        replay_draws(*job.memory,job.items,job.compact_items,job.tape);
#ifdef PSP_V184_SPLIT_STATE
        replay_split_draws(*job.memory,job.split_items,job.split_tape);
#endif
        inner_->sync();
        if(!scope.ok())throw std::runtime_error(scope.failure_message());
        job.work_ns=now_ns()-start;
    }
    void account(const Job& job){
        ++metrics.snapshot_lists;metrics.snapshot_draws+=job.items.size()+job.compact_items.size();
#ifdef PSP_V184_SPLIT_STATE
        if(!job.split_items.empty()){
            ++metrics.split_lists;metrics.snapshot_draws+=job.split_items.size();
            const auto& s=job.split_tape.stats;
            metrics.split_draws+=s.captures;metrics.split_reuses+=s.reuses;
#ifdef PSP_V246_PACKED_TAPE
            metrics.split_raw_blocks+=s.raw_blocks;metrics.split_tail_copies+=s.tails;
#endif
            metrics.split_compares+=s.compares;metrics.split_audits+=s.audits;metrics.split_audit_failures+=s.audit_failures;
            metrics.split_full_bytes+=job.split_tape.full_bytes();metrics.split_encoded_bytes+=job.split_tape.encoded_bytes();
        }
#endif
        if(!job.compact_items.empty()){++metrics.compact_lists;metrics.compact_draws+=job.compact_items.size();
            metrics.compact_full_bytes+=job.tape.full_bytes();metrics.compact_encoded_bytes+=job.tape.encoded_bytes();}
        if(deferred328_){const auto s=job.snapshot->deferred_stats328();metrics.deferred328_requests+=s.requests;
            metrics.deferred328_dedup+=s.dedup;metrics.deferred328_finalized+=s.finalized;metrics.deferred328_spills+=s.spills;metrics.deferred335_merges+=s.merged335;}
        metrics.snapshot_bytes+=job.snapshot->planned_bytes();metrics.work_ns+=job.work_ns;
        metrics.max_snapshot_bytes=std::max<std::uint64_t>(metrics.max_snapshot_bytes,job.snapshot->planned_bytes());
    }
    void recycle(std::unique_ptr<psp::v113::ReadSnapshot> snapshot,psp::v256::Table tokens={}) noexcept {
        if(snapshot&&!spare_){spare_=std::move(snapshot);spare256_=std::move(tokens);}
    }
    void recycle_job(Job& job) noexcept {
        recycle(std::move(job.snapshot),std::move(job.tokens256));
        if(record_count()==0){
            if(records_.capacity()<job.items.capacity()){job.items.clear();records_.swap(job.items);}
            if(compact_records_.capacity()<job.compact_items.capacity()){job.compact_items.clear();compact_records_.swap(job.compact_items);}
            if(tape_.capacity()<job.tape.capacity()){job.tape.reset();std::swap(tape_,job.tape);}
#ifdef PSP_V184_SPLIT_STATE
            if(split_records_.capacity()<job.split_items.capacity()){job.split_items.clear();split_records_.swap(job.split_items);}
            if(split_tape_.capacity()<job.split_tape.capacity()){job.split_tape.reset(split_audit_);std::swap(split_tape_,job.split_tape);}
#endif
        }
    }
    void complete_worker(Fence reason){
#ifdef PSP_V395_OWNER_TIME
    psp::v395::Scope scope395(psp::v395::Category::GeFence);
#endif
        if(!worker_.outstanding())return;
        const auto start=now_ns();
        const bool ready=worker_.ready();
        auto result=worker_.drain();
        const auto wait=now_ns()-start;
        metrics.wait_ns+=wait;
        if(result.error){++metrics.failed_reads;std::rethrow_exception(result.error);}
        if(!result.job)throw std::runtime_error("GE worker lost snapshot completion");
        const auto& job=*result.job;
        const auto gap=start>=job.submitted_ns?start-job.submitted_ns:0;
        auto sample=[&](auto& totals){
            auto& f=totals[static_cast<unsigned>(reason)];++f.count;f.ready+=ready;
            f.gap_ns+=gap;f.wait_ns+=wait;f.work_ns+=job.work_ns;
        };
        sample(metrics.fences);if(job.combat)sample(metrics.combat_fences);
        account(job);++metrics.completed_jobs;recycle_job(*result.job);
    }
    static void audio_copy_entry342(void* ptr)noexcept{
        auto& task=*static_cast<AudioCopy342*>(ptr);
        const auto start=now_ns();
        auto read_task342=[&](auto a,auto n,auto out){
#ifdef PSP_V441_PARALLEL_BURST
            if(task.burst441)return psp::v441::copy(static_cast<const GuestMemory&>(*task.memory),a,n,out,task.audit441,task.copy441,[&]{return read_snapshot_bytes(*task.memory,a,n,out,task.raw);});
#endif
            return read_snapshot_bytes(*task.memory,a,n,out,task.raw);
        };
#ifdef PSP_V443_BALANCED_BURST
        task.ok=psp::v443::partition(*task.plan,task.begin,task.end,read_task342,task.burst441&&psp::v443::indexed());
#else
        task.ok=task.plan->copy_parallel_partition(task.begin,task.end,read_task342);
#endif
        task.work_ns=now_ns()-start;
    }
    bool audio_seal342(){
        // Existing audio thread runs only a bounded tail, never a GPU draw.
        // All guest writes remain paused until both copy partitions complete.
        if(!plan_->prepare_parallel_seal(true))return false;
        const bool source1145=psp::v1140::select1145(*plan_,static_cast<const GuestMemory&>(*memory_));
#ifdef PSP_V943_ATLAS_EXTERNAL
        if(!source1145)psp::v943::select(*plan_,static_cast<const GuestMemory&>(*memory_));
#endif
#ifdef PSP_V944_ATLAS_PARALLEL
        if(!source1145)psp::v944::select(*plan_,static_cast<const GuestMemory&>(*memory_));
#endif
        const auto n=plan_->planned_bytes();
        auto finish943=[&](bool ok){
            if(ok&&source1145)ok=psp::v1140::finish1145(*plan_,[&](auto a,auto n,auto out){return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);});
#ifdef PSP_V944_ATLAS_PARALLEL
            if(ok&&!source1145)ok=psp::v944::finalize(*plan_,[&](auto a,auto n,auto out){return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);});
#endif
            const bool z=plan_->finish_parallel_seal(ok);
            if(source1145){if(z)psp::v1140::audit1145(*plan_);return z;}
#ifdef PSP_V944_ATLAS_PARALLEL
            if(z&&!psp::v944::verify(*plan_))return false;
#endif
#ifdef PSP_V943_ATLAS_EXTERNAL
            return z&&psp::v943::verify(*plan_);
#else
            return z;
#endif
        };
        // Existing V165 split already establishes destination cache-line
        // alignment. Advance by whole cache lines to the bounded tail;
        // no ReadSnapshot header/ABI change or AOT rebuild needed.
        const auto half=plan_->parallel_split();
#ifndef PSP_V443_BALANCED_BURST
#ifdef PSP_V450_CORE3_COPY
        const auto desired=n-psp::v450::tail(n);
#else
        const auto desired=n-std::min<std::size_t>(n/4u,256u<<10);
#endif
#endif
#ifdef PSP_V443_BALANCED_BURST
        const bool use443split=psp::v441::mode!=psp::v441::Mode::Off&&!psp::v441::revoked&&psp::v365::mode==psp::v365::Mode::Fast&&psp::v443::balance();
        const auto mid=psp::v443::split(n,half,use443split);
#else
        const auto mid=half&&desired>=half?half+((desired-half+31u)&~std::size_t(31u)):0u;
#endif
#ifdef PSP_V441_PARALLEL_BURST
        const bool burst441=psp::v441::mode!=psp::v441::Mode::Off&&!psp::v441::revoked&&psp::v365::mode==psp::v365::Mode::Fast;
        const bool audit441=psp::v441::mode==psp::v441::Mode::Audit;
        psp::v441::Local owner441{};
#endif
        auto copy_owner=[&](std::size_t lo,std::size_t hi){
            auto read_owner342=[&](auto a,auto size,auto out){
#ifdef PSP_V441_PARALLEL_BURST
                if(burst441)return psp::v441::copy(static_cast<const GuestMemory&>(*memory_),a,size,out,audit441,owner441,[&]{return read_snapshot_bytes(*memory_,a,size,out,raw_copy_);});
#endif
                return read_snapshot_bytes(*memory_,a,size,out,raw_copy_);
            };
#ifdef PSP_V443_BALANCED_BURST
            return psp::v443::partition(*plan_,lo,hi,read_owner342,burst441&&psp::v443::indexed());
#else
            return plan_->copy_parallel_partition(lo,hi,read_owner342);
#endif
        };
        AudioCopy342 task{plan_.get(),memory_,mid,n,raw_copy_};
#ifdef PSP_V441_PARALLEL_BURST
        task.burst441=burst441;task.audit441=audit441;
#endif
        if(!mid||mid>=n||!audio_submit342_(&audio_copy_entry342,&task)){
            ++metrics.audio342_refused;
#ifdef PSP_V441_PARALLEL_BURST
            if(burst441){const bool ok=finish943(copy_owner(0,n));auto& st=psp::v441::stats;++st.refused;if(ok)++st.plans;psp::v441::accumulate(st.copy,owner441);if(owner441.mismatch)psp::v441::revoked=true;return ok;}
#endif
            return finish943(copy_owner(0,n));
        }
        const bool busy=worker_.outstanding()&&!worker_.ready();
        std::size_t cut832=mid;bool aux832=false;
        AudioCopy342 extra832{plan_.get(),memory_,mid,mid,raw_copy_};
        if(psp::v832::mode&&aux_submit832_&&aux_wait832_){
            auto& st=psp::v832::stats;++st.calls;
            const auto desired832=psp::v832::cut(n,mid);
            if(desired832<mid){
                ++st.eligible;extra832.begin=desired832;
#ifdef PSP_V441_PARALLEL_BURST
                extra832.burst441=burst441;extra832.audit441=audit441||psp::v832::mode==1u;
#endif
                // Both workers receive disjoint immutable destination partitions.
                // If the audio queue is not empty, submit refuses and baseline
                // owner/core3 partition remains unchanged.
                if(aux_submit832_(&audio_copy_entry342,&extra832)){aux832=true;cut832=desired832;++st.accepted;st.bytes+=mid-cut832;}
                else ++st.refused;
            }
        }
        const auto start=now_ns();
        const bool own=copy_owner(0,cut832);
        const auto copied=now_ns();
        audio_wait342_(); // joins dedicated core3 before publishing any bytes
        const auto core3_done832=now_ns();
        if(aux832)aux_wait832_(); // stack job and immutable plan live until both joins
        const auto done=aux832?now_ns():core3_done832;
        if(aux832){
            auto& st=psp::v832::stats;st.worker_ns+=extra832.work_ns;
            st.wait_ns+=done-core3_done832;st.owner_ns+=copied-start;if(!extra832.ok)++st.failures;
        }
#ifdef PSP_V482_ADAPTIVE_CORE3
        if(psp::v450::active&&psp::v450::mode==psp::v450::Mode::Adaptive)
            psp::v482::balance.observe(n-(mid-cut832),cut832,copied-start,task.work_ns,core3_done832-copied);
#endif
        ++metrics.audio342_seals;metrics.audio342_bytes+=n;metrics.audio342_helper_bytes+=n-cut832;
        metrics.audio342_owner_ns+=copied-start;metrics.audio342_wait_ns+=done-copied;
        metrics.audio342_worker_ns+=task.work_ns+(aux832?extra832.work_ns:0u);if(busy)++metrics.audio342_gpu_busy;
        const bool ok=own&&task.ok&&(!aux832||extra832.ok);if(!ok)++metrics.audio342_failures;
#ifdef PSP_V441_PARALLEL_BURST
        if(burst441){const bool sealed=finish943(ok);auto& st=psp::v441::stats;++st.submitted;if(sealed)++st.plans;st.helper_bytes+=n-cut832;psp::v441::accumulate(st.copy,owner441);psp::v441::accumulate(st.copy,task.copy441);if(aux832)psp::v441::accumulate(st.copy,extra832.copy441);if(owner441.mismatch||task.copy441.mismatch||(aux832&&extra832.copy441.mismatch))psp::v441::revoked=true;return sealed;}
#endif
        return finish943(ok);
    }
    bool seal_with_idle_worker(bool allowed){
#ifdef PSP_V395_OWNER_TIME
    psp::v395::Scope scope395(psp::v395::Category::GeSeal);
#endif
        if(psp::v367::mode!=psp::v367::Mode::Off&&!psp::v367::revoked&&psp::v365::mode==psp::v365::Mode::Off&&
           !tokens_enabled256_&&compare_copy_==psp::v212::Mode::Off&&
           !aligned_copy_&&!parallel_seal_&&!copy_worker339_.active()&&!audio_submit342_&&
           psp::v349::mode==psp::v349::Mode::Off
#ifdef PSP_V362_SNAPSHOT_EPOCH
           &&psp::v362::mode==psp::v362::Mode::Off&&psp::v363::mode==psp::v363::Mode::Off
#endif
           ){
            const bool result=plan_->seal(true,[&](auto a,auto n,auto out){
                auto& st=psp::v367::stats;++st.ranges;
                const auto* src=static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n);
                if(!psp::v367::revoked&&psp::v367::eligible(src,out,n)){
                    const auto bulk=psp::v367::copy_exact(src,out,n);
                    ++st.burst_ranges;st.burst_bytes+=bulk;st.exact_bytes+=n;
                    if(psp::v367::mode==psp::v367::Mode::Audit){
                        ++st.audits;st.audit_bytes+=n;
                        if(std::memcmp(src,out,n)!=0){++st.mismatch;psp::v367::revoked=true;
                            return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);}
                    }
                    return true;
                }
                st.fallback_bytes+=n;return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);
            });
            if(result)++psp::v367::stats.plans;
            return result;
        }
        if(psp::v365::mode!=psp::v365::Mode::Off&&!psp::v365::revoked&&
           !tokens_enabled256_&&compare_copy_==psp::v212::Mode::Off&&
           !aligned_copy_&&!parallel_seal_&&!copy_worker339_.active()&&
#ifdef PSP_V441_PARALLEL_BURST
           (!audio_submit342_||psp::v441::mode!=psp::v441::Mode::Off)&&
#else
           !audio_submit342_&&
#endif
           psp::v349::mode==psp::v349::Mode::Off
#ifdef PSP_V362_SNAPSHOT_EPOCH
           &&psp::v362::mode==psp::v362::Mode::Off&&psp::v363::mode==psp::v363::Mode::Off
#endif
           ){
#ifdef PSP_V441_PARALLEL_BURST
            if(psp::v441::mode!=psp::v441::Mode::Off&&!psp::v441::revoked&&psp::v365::mode==psp::v365::Mode::Fast&&audio_submit342_&&audio_wait342_&&allowed&&worker_.active()&&plan_->planned_bytes()>=(256u<<10))return audio_seal342();
#endif
            const bool result=psp::v1140::seal(*plan_,static_cast<const GuestMemory&>(*memory_),[&](auto a,auto n,auto out){
                auto& st=psp::v365::stats;++st.ranges;
                const auto* src=static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n);
                if(!psp::v365::revoked&&psp::v365::eligible(src,out,n)){
                    std::size_t bulk;
                    if(psp::v371::mode!=psp::v371::Mode::Off&&!psp::v371::revoked){
                        const auto result=psp::v371::copy_exact(src,out,n);auto& u=psp::v371::stats;
                        ++u.ranges;u.bulk_bytes+=result.bulk;u.unrolled_bytes+=result.unrolled;bulk=result.bulk;
                        if(psp::v371::mode==psp::v371::Mode::Audit){
                            ++u.audits;u.audit_bytes+=n;
                            if(std::memcmp(src,out,n)!=0){++u.mismatch;psp::v371::revoked=true;bulk=psp::v365::copy_exact(src,out,n);}
                        }
                    }else bulk=psp::v365::copy_exact(src,out,n);
                    ++st.burst_ranges;st.burst_bytes+=bulk;st.exact_bytes+=n;
                    if(psp::v365::mode==psp::v365::Mode::Audit){
                        ++st.audits;st.audit_bytes+=n;
                        if(std::memcmp(src,out,n)!=0){++st.mismatch;psp::v365::revoked=true;
                            return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);}
                    }
                    return true;
                }
                st.fallback_bytes+=n;return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);
            });
            if(result)++psp::v365::stats.plans;
            return result;
        }
#ifdef PSP_V362_SNAPSHOT_EPOCH
        if(psp::v363::mode!=psp::v363::Mode::Off&&psp::v362::mode==psp::v362::Mode::Off&&!tokens_enabled256_&&
           compare_copy_==psp::v212::Mode::Off&&!aligned_copy_&&!parallel_seal_&&
           !copy_worker339_.active()&&!audio_submit342_&&psp::v349::mode==psp::v349::Mode::Off){
            return plan_->seal_slots363(true,memory_->v362_snapshot_identity(),
              [&](auto a,auto n){return memory_->v362_snapshot_epoch(a,n);},
              [&](auto a,auto n){return static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n);},
              [&](auto a,auto n,auto out){return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);});
        }
        if(psp::v362::mode!=psp::v362::Mode::Off&&!tokens_enabled256_&&
           compare_copy_==psp::v212::Mode::Off&&!aligned_copy_&&!parallel_seal_&&
           !copy_worker339_.active()&&!audio_submit342_&&psp::v349::mode==psp::v349::Mode::Off){
            // Only this owner reads the live epoch map; worker never retains
            // guest pointers or sees tokens. Exact old destination stays in
            // the recycled, fence-protected buffer.
            return plan_->seal_epoch362(true,memory_->v362_snapshot_identity(),
              [&](auto a,auto n){return memory_->v362_snapshot_epoch(a,n);},
              [&](auto a,auto n){return static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n);},
              [&](auto a,auto n,auto out){return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);});
        }
#endif
        if(tokens_enabled256_){
            current256_.clear();
            return plan_->seal(true,[&](auto a,auto n,auto out){
                if(const auto* raw=static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n)){
                    return psp::v256::copy(raw,out,a,n,prior256_,current256_,seq256_,metrics.tokens256,fast_equal262_);
                }
                memory_->copy_out(a,{out,n});metrics.tokens256.copied+=n;return true;
            });
        }
        if(compare_copy_!=psp::v212::Mode::Off){
            // Owner is the unique writer to this plan. No parallel copy, no
            // live pointers escape, and unchanged destination bytes are only
            // kept after an exact comparison of the entire requested span.
            return plan_->seal(true,[&](auto a,auto n,auto out){
                if(n>=4096u){
                    if(const auto* src=static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n)){
                        psp::v212::copy_exact(src,out,n,compare_copy_,metrics.compare_copy);
                        return true;
                    }
                    ++metrics.compare_copy.raw_misses;
                }
                memory_->copy_out(a,{out,n});metrics.compare_copy.copied+=n;
                return true;
            });
        }
        if(psp::v349::mode!=psp::v349::Mode::Off&&!psp::v349::revoked&&
           !aligned_copy_&&!parallel_seal_&&!copy_worker339_.active()&&!audio_submit342_){
            return plan_->seal_grouped349(true,[&](auto a,auto n,auto out){
                return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);
            },psp::v349::mode==psp::v349::Mode::Audit);
        }
        if(audio_submit342_&&audio_wait342_&&!aligned_copy_&&allowed&&worker_.active()&&
           plan_->planned_bytes()>=(256u<<10))return audio_seal342();
        const bool aux339=copy_worker339_.active()&&!(tokens_enabled256_||aligned_copy_);
        if((!parallel_seal_&&!aux339)||aligned_copy_||!allowed||!worker_.active()||
           plan_->planned_bytes()<(256u<<10)){
            return plan_->seal(true,[&](auto a,auto n,auto out){
                return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);
            });
        }
        // Never delay a prior rendering job just to start a copy task.
        const bool gpu_busy=worker_.outstanding()&&!worker_.ready();
        if(!aux339&&gpu_busy){
            ++metrics.parallel_busy;
            return plan_->seal(true,[&](auto a,auto n,auto out){
                return read_snapshot_bytes(*memory_,a,n,out,raw_copy_);
            });
        }
        if(!aux339&&worker_.outstanding())complete_worker(Fence::NextJob);
        // The auxiliary worker may run alongside the previous GPU job,
        // which owns a different sealed immutable snapshot. No live guest
        // writes resume until both disjoint partitions complete.
        auto& copy_worker=aux339?copy_worker339_:worker_;
        if(!plan_->prepare_parallel_seal(true))return false;
        const auto n=plan_->planned_bytes();
        const auto mid=plan_->parallel_split();
        auto copy_owner=[&](std::size_t begin,std::size_t end){
            return plan_->copy_parallel_partition(begin,end,[&](auto a,auto size,auto out){
                return read_snapshot_bytes(*memory_,a,size,out,raw_copy_);
            });
        };
        std::unique_ptr<Job> task;
        if(mid&&mid<n){
            task=std::move(copy_spare_);
            if(!task)try{task=std::make_unique<Job>();}catch(...){}
        }
        if(!task){
            ++metrics.parallel_refused;
            return plan_->finish_parallel_seal(copy_owner(0,n));
        }
        task->copy_target=plan_.get();task->copy_begin=mid;task->copy_end=n;
        task->memory=memory_;task->copy_raw=raw_copy_;
        if(!copy_worker.submit(task)){
            ++metrics.parallel_refused;
            task->copy_target=nullptr;task->memory=nullptr;copy_spare_=std::move(task);
            return plan_->finish_parallel_seal(copy_owner(0,n));
        }
        const auto start=now_ns();
        const bool own=copy_owner(0,mid);
        const auto copied=now_ns();
        auto result=copy_worker.drain(); // fence both partitions, not a render job
        const auto done=now_ns();
        ++metrics.parallel_seals;metrics.parallel_bytes+=n;
        if(aux339){++metrics.aux339_seals;metrics.aux339_bytes+=n;if(gpu_busy)++metrics.aux339_gpu_busy;}
        metrics.parallel_owner_ns+=copied-start;
        metrics.parallel_wait_ns+=done-copied;
        if(result.job)metrics.parallel_worker_ns+=result.job->work_ns;
        const bool ok=own&&result.job&&!result.error&&result.job->copy_ok;
        if(result.job){
            result.job->copy_target=nullptr;result.job->memory=nullptr;
            result.job->copy_ok=false;copy_spare_=std::move(result.job);
        }
        if(!ok)++metrics.parallel_failures;
        return plan_->finish_parallel_seal(ok);
    }
    void clear() noexcept{records_.clear();compact_records_.clear();tape_.reset();
#ifdef PSP_V184_SPLIT_STATE
        split_records_.clear();split_tape_.reset(split_audit_);
#endif
        recycle(std::move(plan_));prior256_.clear();current256_.clear();memory_=nullptr;plan_started_ns_=0;if(memo_indices_)index_memo_.reset_plan();if(cache_footprints_)footprint_cache_.reset_plan();if(cover_enabled255_)cover255_.reset_plan();}
    void replay_live(){
        complete_worker(Fence::Fallback);
        if(record_count()==0){clear();return;}
        auto items=std::move(records_);auto compact=std::move(compact_records_);auto tape=std::move(tape_);auto* mem=memory_;
#ifdef PSP_V184_SPLIT_STATE
        auto split=std::move(split_records_);auto split_tape=std::move(split_tape_);
#endif
        clear();replay_draws(*mem,items,compact,tape);
        metrics.live_replay_draws+=items.size()+compact.size();
#ifdef PSP_V184_SPLIT_STATE
        replay_split_draws(*mem,split,split_tape);metrics.live_replay_draws+=split.size();
#endif
    }
    void fallback_now(){
        if(!fallback_){++metrics.fallback_lists;fallback_=true;}
        replay_live();
    }
public:
    struct OwnerSample {std::uint64_t draws{},sampled{},planning_ns{},record_ns{},lists{},preseal_ns{},seal_ns{},bytes{},ranges{};};
    struct Metrics {
        std::uint64_t snapshot_lists{},snapshot_draws{},snapshot_bytes{},max_snapshot_bytes{},copy_ns{},fallback_lists{},live_replay_draws{},stalled_boundaries{},failed_reads{},
          queued_jobs{},completed_jobs{},worker_refusals{},work_ns{},wait_ns{},pool_reuses{};
        std::array<FenceSample,static_cast<unsigned>(Fence::Count)> fences{},combat_fences{};
        OwnerSample owner{},combat_owner{};
        std::uint64_t compact_lists{},compact_draws{},compact_full_bytes{},compact_encoded_bytes{};
#ifdef PSP_V184_SPLIT_STATE
        std::uint64_t split_lists{},split_draws{},split_reuses{},split_compares{},split_audits{},split_audit_failures{},split_full_bytes{},split_encoded_bytes{};
#ifdef PSP_V246_PACKED_TAPE
        std::uint64_t split_raw_blocks{},split_tail_copies{};
#endif
#endif
        std::uint64_t parallel_seals{},parallel_bytes{},parallel_owner_ns{},parallel_worker_ns{},
            parallel_wait_ns{},parallel_busy{},parallel_refused{},parallel_failures{};
        std::uint64_t aux339_seals{},aux339_bytes{},aux339_gpu_busy{};
        std::uint64_t audio342_seals{},audio342_bytes{},audio342_helper_bytes{},audio342_gpu_busy{},
            audio342_owner_ns{},audio342_worker_ns{},audio342_wait_ns{},audio342_refused{},audio342_failures{};
        std::uint64_t deferred328_requests{},deferred328_dedup{},deferred328_finalized{},deferred328_spills{},deferred335_merges{};
        psp::v212::Counters compare_copy{};
        psp::v256::OwnerStats tokens256{};std::uint64_t local_jobs370{};
    } metrics;
    explicit SnapshotReplayRenderer(std::unique_ptr<GeRenderer> inner):inner_(std::move(inner)){
        if(!inner_)throw std::invalid_argument("Missing original GE renderer");
    }
    bool start_worker(psp::v118::Hooks hooks){
        return worker_.start(std::move(hooks),[this](Job& job){execute_snapshot(job);});
    }
    bool set_aux_copy832(std::function<bool(void(*)(void*)noexcept,void*)> submit,std::function<void()> wait){
        if(record_count()||worker_.outstanding()||!worker_.active()||copy_worker339_.active()||!audio_submit342_||!audio_wait342_||!submit||!wait)return false;
        aux_submit832_=std::move(submit);aux_wait832_=std::move(wait);return true;
    }
    bool set_audio_copy342(std::function<bool(void(*)(void*)noexcept,void*)> submit,std::function<void()> wait){
        if(record_count()||worker_.outstanding()||!worker_.active()||copy_worker339_.active()||!submit||!wait)return false;
        audio_submit342_=std::move(submit);audio_wait342_=std::move(wait);return true;
    }
    bool start_copy_worker339(psp::v118::Hooks hooks){
        if(record_count()||worker_.outstanding()||!worker_.active())return false;
        return copy_worker339_.start(std::move(hooks),[this](Job& job){
            if(!job.copy_target||!job.memory)throw std::logic_error("V339 copy worker received a render job");
            execute_snapshot(job);
        });
    }
    bool copy_worker339_active()const noexcept{return copy_worker339_.active();}
    void allow_async_finish(bool verified_read_only_no_effect_callback) noexcept{
        async_finish_permitted_=verified_read_only_no_effect_callback;
    }
    bool async_active()const noexcept{return worker_.active();}
    // Owner-only inquiry. Never touch renderer state while worker is active
    // on an outstanding job. Unknown/dirty targets retain full capture.
    void set_framebuffer_authority(std::function<bool(std::uint32_t)> current){
        framebuffer_current_=std::move(current);
    }
    void set_combat(bool value)noexcept{combat_=value;}
    void set_pump_overlap(bool enabled)noexcept{defer_pump_exit_=enabled;}
    void set_aligned_copy(bool enabled){if(enabled&&(compare_copy_!=psp::v212::Mode::Off||tokens_enabled256_))throw std::logic_error("V212/V256 and aligned seal are exclusive");aligned_copy_=enabled;}
    void set_fast_equal262(){if(!tokens_enabled256_||record_count()||worker_.outstanding())throw std::logic_error("V262 requires exact V256 tokens before draws");fast_equal262_=true;}
    void set_geometry_tokens257(){if(!tokens_enabled256_||record_count()||worker_.outstanding())throw std::logic_error("V257 requires enabled exact V256 tokens before draws");token_geometry257_=true;}
    bool set_local370(unsigned mode)noexcept{
        if((mode!=1u&&mode!=2u)||tokens_enabled256_||record_count()||worker_.outstanding())return false;
        local_mode370_=mode;return true;
    }
    unsigned local_mode370()const noexcept{return local_mode370_;}
    void set_tokens256(bool audit){
        if(local_mode370_||record_count()||worker_.outstanding()||aligned_copy_||parallel_seal_||compare_copy_!=psp::v212::Mode::Off)
            throw std::logic_error("V256 requires ordinary exclusive snapshot seal");
        tokens_enabled256_=true;tokens_audit256_=audit;
    }
    void set_compare_copy(psp::v212::Mode mode){
        if(record_count()||worker_.outstanding()||aligned_copy_||parallel_seal_||tokens_enabled256_)throw std::logic_error("V212 requires ordinary exclusive snapshot seal");
        compare_copy_=mode;
    }
    void set_owner_profile(bool enabled)noexcept{owner_profile_=enabled;}
    void set_compact_state(bool enabled){
        if(record_count()||worker_.outstanding())throw std::logic_error("Do not change GE state encoding in flight");
        compact_state_=enabled;
    }
#ifdef PSP_V184_SPLIT_STATE
#if defined(PSP_V250_GROUP_TAPE)
    void set_group_fast336(bool value)noexcept{group_fast336_=value;}
#endif
    void set_split_state(bool audit){
        if(record_count()||worker_.outstanding()||compact_state_)throw std::logic_error("V184 exclusive state tape required");
        split_state_=true;split_audit_=audit;split_tape_.reset(audit);
    }
#endif
    void set_parallel_seal(bool enabled){
        if(record_count()||worker_.outstanding())throw std::logic_error("Cannot change seal strategy in flight");
        if(enabled&&(compare_copy_!=psp::v212::Mode::Off||tokens_enabled256_))throw std::logic_error("V212/V256 and parallel seal are exclusive");
        parallel_seal_=enabled;
    }
    void set_deferred328(bool enabled)noexcept{deferred328_=enabled;}
    void set_premerge335(unsigned depth)noexcept{premerge_depth335_=std::min(depth,2u);}
    void set_raw_copy(bool enabled){
        if(record_count()||worker_.outstanding())throw std::logic_error("Cannot change copy strategy in flight");
        raw_copy_=enabled;
    }
    void set_range_cursor(bool enabled){if(record_count()||worker_.outstanding())throw std::logic_error("Cannot change snapshot cursor in flight");range_cursor_=enabled;}
    void set_layout325(bool enabled)noexcept{layout_enabled325_=enabled;}
    void set_span326(bool enabled)noexcept{span_enabled326_=enabled;}
    const psp::v325::LayoutCache& layout325()const noexcept{return layout325_;}
    void set_footprint_cache(bool enabled)noexcept{cache_footprints_=enabled;footprint_cache_.reset_plan();}
    [[nodiscard]] const psp::v115::Footprints144& footprint_cache()const noexcept{return footprint_cache_;}
    void set_cover255(bool enabled)noexcept{cover_enabled255_=enabled;cover255_.reset_plan();}
    [[nodiscard]] const psp::v255::CoverProof& cover255()const noexcept{return cover255_;}
    void set_index_extrema254(bool enabled)noexcept{fast_index254_=enabled;}
    void set_index_memo(bool enabled)noexcept{memo_indices_=enabled;index_memo_.reset_plan();}
    [[nodiscard]] const psp::v115::IndexRanges136& index_memo()const noexcept{return index_memo_;}
    // GE's scope-exit sync was written for deferred *live* guest reads.
    // A completed list already sealed every byte and submitted an immutable
    // job at FINISH. Repeating sync at pump exit immediately fences that job,
    // eliminating all owner overlap. Keep only that one job outstanding;
    // any partial/live/unsubmitted list follows the original synchronization.
    void pump_exit(){
        if(defer_pump_exit_&&record_count()==0&&worker_.outstanding())return;
        sync();
    }
    static constexpr std::array<const char*,static_cast<unsigned>(Fence::Count)> fence_names{
        "empty_sync","guest_drain","vram_write","stats","next_job","fallback","direct_draw","direct_transfer"};
    void set_enabled(bool value){if(!value&&enabled_)drain();enabled_=value;}
    void draw(GuestMemory& memory,const GeRegisters& regs,Prim prim,std::uint32_t count,
        std::uint32_t vertex,std::uint32_t index) override {
        if(!enabled_||fallback_){complete_worker(Fence::DirectDraw);inner_->draw(memory,regs,prim,count,vertex,index);return;}
        bool accepted=false;
        const bool sampled=owner_profile_&&((++metrics.owner.draws&31u)==0u);
        if(owner_profile_&&combat_)++metrics.combat_owner.draws;
        const auto sample_start=sampled?now_ns():0;
        auto sample_mid=sample_start;
        try{
            if(!plan_){
                if(owner_profile_)plan_started_ns_=now_ns();
                if(spare_&&spare_->ram_bytes()==memory.size()){
                    plan_=std::move(spare_);prior256_=std::move(spare256_);plan_->reset_after_owner_fence();++metrics.pool_reuses;
                }else{plan_=std::make_unique<psp::v113::ReadSnapshot>(memory.size());prior256_.clear();}
                if(deferred328_)plan_->set_deferred328(true,premerge_depth335_); // allocation refusal uses original path
                current256_.clear();
                memory_=&memory;
            }
            const auto color=0x04000000u|(regs.reg[0x9c]&0x1ffff0u);
            const bool capture=worker_.outstanding()||!framebuffer_current_||!framebuffer_current_(color);
            if(memory_==&memory&&record_count()<MaxDraws&&
               psp::v115::add_draw(*plan_,memory,regs,prim,count,vertex,index,capture,memo_indices_?&index_memo_:nullptr,cache_footprints_?&footprint_cache_:nullptr,fast_index254_,cover_enabled255_?&cover255_:nullptr,layout_enabled325_?&layout325_:nullptr,span_enabled326_)==psp::v115::Reject::None){
                if(sampled)sample_mid=now_ns();
#ifdef PSP_V184_SPLIT_STATE
                if(split_state_){
#if defined(PSP_V250_GROUP_TAPE)
                    if(split_records_.empty())split_tape_.set_fast336(group_fast336_);
#endif
                    split_records_.push_back({split_tape_.capture(regs),prim,count,vertex,index});
                }
                else
#endif
                if(compact_state_)compact_records_.push_back({tape_.capture(regs),prim,count,vertex,index});
                // C++20 aggregate placement construction copies the 2.6 KiB
                // original register state directly into reserved vector storage.
                // Avoid the stack aggregate followed by a second full copy.
                else records_.emplace_back(regs,prim,count,vertex,index);
                accepted=true;
            }
        }catch(...){accepted=false;}
        if(sampled&&accepted){
            const auto end=now_ns();
            auto add=[&](OwnerSample& d){++d.sampled;d.planning_ns+=sample_mid-sample_start;d.record_ns+=end-sample_mid;};
            add(metrics.owner);if(combat_)add(metrics.combat_owner);
        }
        if(!accepted){fallback_now();inner_->draw(memory,regs,prim,count,vertex,index);}
    }
    void transfer(GuestMemory& memory,const GeRegisters& regs) override {
#ifdef PSP_V417_OWNER_DETAIL
        psp::v395::Scope detail417(psp::v395::Category::GeTransfer);
#endif
        if(enabled_)fallback_now();else complete_worker(Fence::DirectTransfer);
        inner_->transfer(memory,regs);
    }
    // Called at pump return. A stall or non-completed list cannot retain live
    // pointers past the owner's return. Complete lists already synced.
    void owner_boundary(){
        if(record_count()!=0){
            ++metrics.stalled_boundaries;fallback_now();inner_->sync();
        }
    }
    void sync() override {
#ifdef PSP_V417_OWNER_DETAIL
        psp::v395::Scope detail417(psp::v395::Category::GeSync);
#endif
        const bool allowed=std::exchange(async_finish_permitted_,false);
        if(record_count()==0){complete_worker(Fence::EmptySync);inner_->sync();clear();fallback_=false;return;}
        const auto start=now_ns();
#ifdef PSP_V417_OWNER_DETAIL
        const bool plan_ready417=[&](){psp::v395::Scope detail417(psp::v395::Category::GePlanFinish);return plan_->finish_deferred328();}();
        const bool sealed=plan_ready417&&(aligned_copy_?plan_->seal_aligned(true,[&](auto a,auto n){
#else
        const bool sealed=plan_->finish_deferred328()&&(aligned_copy_?plan_->seal_aligned(true,[&](auto a,auto n){
#endif
            return static_cast<const GuestMemory&>(*memory_).raw_pointer(a,n);
        }):seal_with_idle_worker(allowed));
        const auto seal_elapsed=now_ns()-start;
        metrics.copy_ns+=seal_elapsed;
        if(owner_profile_&&sealed){
            const auto preseal=plan_started_ns_&&start>=plan_started_ns_?start-plan_started_ns_:0u;
            auto add=[&](OwnerSample& d){++d.lists;d.preseal_ns+=preseal;d.seal_ns+=seal_elapsed;
                d.bytes+=plan_->planned_bytes();d.ranges+=plan_->range_count();};
            add(metrics.owner);if(combat_)add(metrics.combat_owner);
        }
        if(!sealed){fallback_now();inner_->sync();fallback_=false;return;}
        std::unique_ptr<Job> job;
        try{job=std::make_unique<Job>();}
        catch(...){fallback_now();inner_->sync();fallback_=false;return;}
        job->items=std::move(records_);job->compact_items=std::move(compact_records_);job->tape=std::move(tape_);job->snapshot=std::move(plan_);job->memory=memory_;job->tokens256=std::move(current256_);job->token_audit256=tokens_audit256_;job->token_geometry257=token_geometry257_;
        if(local_mode370_&&!tokens_enabled256_&&job->tokens256.empty()){
            // Owner assigns exactly one non-recycled identity before publish;
            // worker reads it only, and never touches owner token tables.
            job->local_token370=seq256_.take();
            if(job->local_token370){job->token_audit256=local_mode370_==1;job->token_geometry257=true;++metrics.local_jobs370;}
        }
#ifdef PSP_V184_SPLIT_STATE
        job->split_items=std::move(split_records_);job->split_tape=std::move(split_tape_);
#endif
        clear();fallback_=false;
        complete_worker(Fence::NextJob); // GPU state has exactly one owner for each job
        if(allowed&&worker_.active()){
            job->submitted_ns=now_ns();job->combat=combat_;job->range_cursor=range_cursor_;
            if(worker_.submit(job)){++metrics.queued_jobs;return;}
            ++metrics.worker_refusals;
        }
        try{execute_snapshot(*job);}catch(...){++metrics.failed_reads;throw;}
        account(*job);recycle_job(*job);
    }

    void drain() override {owner_boundary();complete_worker(Fence::GuestDrain);inner_->drain();}
    void drain_for_vram_write(){owner_boundary();complete_worker(Fence::VramWrite);inner_->drain();}
    [[nodiscard]] const p3p3ds::ge::DrawStats& stats()const override{const_cast<SnapshotReplayRenderer*>(this)->complete_worker(Fence::Stats);return inner_->stats();}
};
}
