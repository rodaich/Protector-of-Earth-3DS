#include "p3p3ds/hle/sysmem.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/allegrex_context.hpp"
#include "psprecomp/runtime.hpp"

#include <iostream>
#include <algorithm>
#include <limits>
#include <iterator>

namespace p3p3ds::hle {

// V472: keep the same bounded PSP user address space. Reuse holes, honor
// high and address placement, never overlap live allocations. This is an
// independent implementation based on SysMem API semantics, not game logic.
SysMemManager::SysMemManager(std::uint32_t user_base, std::uint32_t user_end)
    : user_heap_base_(user_base), user_heap_end_(user_end), user_heap_current_(user_base) {
    if (user_base < user_end) free_regions_.emplace(user_base,user_end);
}

std::int32_t SysMemManager::alloc_partition_memory(std::uint32_t partition_id, const std::string &name,
                                                   std::uint32_t type, std::uint32_t size,
                                                   std::uint32_t addr_or_align, bool internal) {
    ++allocation_attempts_;
    auto fail=[&](std::int32_t code){++allocation_failures_;return code;};
    if (!size) return fail(SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED);
    if (partition_id != 2u && partition_id != 1u) return fail(SCE_KERNEL_ERROR_ILLEGAL_PARTITION);
    if (type > static_cast<std::uint32_t>(PspSysMemBlockType::HighAligned))
        return fail(SCE_KERNEL_ERROR_ILLEGAL_MEMBLOCKTYPE);
    const auto block_type=static_cast<PspSysMemBlockType>(type);
    std::uint64_t align=256u;
    if (block_type==PspSysMemBlockType::LowAligned || block_type==PspSysMemBlockType::HighAligned) {
        if (!addr_or_align || (addr_or_align & (addr_or_align-1u)))
            return fail(SCE_KERNEL_ERROR_ILLEGAL_ALIGNMENT_SIZE);
        align=std::max<std::uint64_t>(256u,addr_or_align);
    }
    const std::uint64_t reserved=(std::uint64_t(size)+255u)&~std::uint64_t(255u);
    if (reserved>std::numeric_limits<std::uint32_t>::max()) return fail(SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED);
    const bool high=block_type==PspSysMemBlockType::High || block_type==PspSysMemBlockType::HighAligned;
    auto chosen=free_regions_.end();
    std::uint64_t address=0;
    for (auto it=free_regions_.begin();it!=free_regions_.end();++it) {
        const std::uint64_t lo=it->first,hi=it->second;
        if(hi-lo<reserved) continue;
        std::uint64_t candidate=0;
        if(block_type==PspSysMemBlockType::Addr) candidate=addr_or_align & ~std::uint64_t(255u);
        else if(high) candidate=(hi-reserved)&~(align-1u);
        else candidate=(lo+align-1u)&~(align-1u);
        if(candidate<lo || candidate+reserved>hi) continue;
        address=candidate; chosen=it;
        if(!high) break;
    }
    if(chosen==free_regions_.end() || next_uid_==std::numeric_limits<std::int32_t>::max())
        return fail(SCE_KERNEL_ERROR_MEMBLOCK_ALLOC_FAILED);
    const auto begin=static_cast<std::uint32_t>(address);
    const auto end=static_cast<std::uint32_t>(address+reserved);
    const auto lo=chosen->first,hi=chosen->second;
    const auto uid=next_uid_++;
    PartitionBlock block{uid,partition_id,name,block_type,size,begin,static_cast<std::uint32_t>(reserved),internal};
    blocks_.emplace(uid,std::move(block));
    free_regions_.erase(chosen);
    if(lo<begin) free_regions_.emplace(lo,begin);
    if(end<hi) free_regions_.emplace(end,hi);
    user_heap_current_=std::max(user_heap_current_,end);
    return uid;
}

std::int32_t SysMemManager::free_partition_memory(std::int32_t uid, bool internal) {
    const auto it=blocks_.find(uid);
    if(it==blocks_.end() || it->second.internal!=internal) return SCE_KERNEL_ERROR_UNKNOWN_UID;
    auto begin=it->second.address,end=begin+it->second.reserved_size;
    auto next=free_regions_.lower_bound(begin);
    if(next!=free_regions_.begin()){
        const auto prev=std::prev(next);
        if(prev->second==begin){begin=prev->first;free_regions_.erase(prev);}
    }
    if(next!=free_regions_.end() && next->first==end){end=next->second;free_regions_.erase(next);}
    free_regions_.emplace(begin,end);
    blocks_.erase(it);++frees_;
    if(end==user_heap_current_ || end==user_heap_end_){
        user_heap_current_=user_heap_base_;
        for(const auto &[id,block]:blocks_) user_heap_current_=std::max(user_heap_current_,block.address+block.reserved_size);
    }
    return 0;
}

std::uint32_t SysMemManager::get_block_head_addr(std::int32_t uid, bool internal) const {
    auto it = blocks_.find(uid);
    if (it == blocks_.end() || it->second.internal!=internal) {
        return 0u;
    }
    return it->second.address;
}

const PartitionBlock *SysMemManager::find_block(std::int32_t uid) const {
    auto it = blocks_.find(uid);
    return it != blocks_.end() ? &it->second : nullptr;
}

std::uint32_t SysMemManager::total_free_memory(std::uint32_t) const noexcept {
    std::uint32_t total=0; for(const auto &[lo,hi]:free_regions_) total+=hi-lo; return total;
}

std::uint32_t SysMemManager::max_free_memory(std::uint32_t) const noexcept {
    std::uint32_t largest=0; for(const auto &[lo,hi]:free_regions_) largest=std::max(largest,hi-lo); return largest;
}

void sceKernelSetCompiledSdkVersion600_602(KernelState &kernel, std::uint32_t version) noexcept {
    kernel.set_compiled_sdk_version(version);
}

void sceKernelSetCompilerVersion(KernelState &kernel, std::uint32_t version) noexcept {
    kernel.set_compiler_version(version);
}

void register_sysmem_user_for_user(psprecomp::Runtime &runtime, KernelState &kernel) {
    // SysMemUserForUser::0x35669D4C - sceKernelSetCompiledSdkVersion600_602
    runtime.register_hle("SysMemUserForUser", 0x35669D4Cu,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const std::uint32_t version = ctx.gpr[4]; // $a0
            sceKernelSetCompiledSdkVersion600_602(kernel, version);
            ctx.set_gpr(2, 0u); // $v0 = 0 (SCE_KERNEL_ERROR_OK)
        });

    // SysMemUserForUser::0xF77D77CB - sceKernelSetCompilerVersion
    runtime.register_hle("SysMemUserForUser", 0xF77D77CBu,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const std::uint32_t version = ctx.gpr[4]; // $a0
            sceKernelSetCompilerVersion(kernel, version);
            ctx.set_gpr(2, 0u); // $v0 = 0 (SCE_KERNEL_ERROR_OK)
        });

    // SysMemUserForUser::0x237DBD4F - sceKernelAllocPartitionMemory
    runtime.register_hle("SysMemUserForUser", 0x237DBD4Fu,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const std::uint32_t partition = ctx.gpr[4]; // $a0
            const std::uint32_t name_ptr = ctx.gpr[5];  // $a1
            const std::uint32_t type = ctx.gpr[6];      // $a2
            const std::uint32_t size = ctx.gpr[7];      // $a3
            const std::uint32_t addr_align = ctx.gpr[8]; // $t0 (5th argument in Allegrex ABI)
            const std::string name = name_ptr != 0u ? rt.memory().read_c_string(name_ptr, 64u) : "";
            const std::int32_t uid = kernel.sysmem().alloc_partition_memory(partition, name, type, size, addr_align);
            ctx.set_gpr(2, static_cast<std::uint32_t>(uid)); // $v0
        });

    // SysMemUserForUser::0x9D9A5BA1 - sceKernelGetBlockHeadAddr
    runtime.register_hle("SysMemUserForUser", 0x9D9A5BA1u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const auto uid = static_cast<std::int32_t>(ctx.gpr[4]); // $a0
            const std::uint32_t addr = kernel.sysmem().get_block_head_addr(uid);
            ctx.set_gpr(2, addr); // $v0
        });

    // SysMemUserForUser::0xB6D61D02 - sceKernelFreePartitionMemory
    runtime.register_hle("SysMemUserForUser", 0xB6D61D02u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const auto uid = static_cast<std::int32_t>(ctx.gpr[4]); // $a0
            const std::int32_t res = kernel.sysmem().free_partition_memory(uid);
            ctx.set_gpr(2, static_cast<std::uint32_t>(res)); // $v0
        });

    // SysMemUserForUser::0x13A5ABEF - printf / sceKernelPrintf
    runtime.register_hle("SysMemUserForUser", 0x13A5ABEFu,
        [](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            // DIRTY_FIRST_FRAME: minimal printf stub for PSP kernel debug output
            ctx.set_gpr(2, 0u); // $v0 = 0
        });

    // SysMemUserForUser::0xF9100EB9 - sceKernelTotalFreeMemSize
    runtime.register_hle("SysMemUserForUser", 0xF9100EB9u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            ctx.set_gpr(2, kernel.sysmem().total_free_memory());
        });

    // SysMemUserForUser::0xA291F107 - sceKernelMaxFreeMemSize
    runtime.register_hle("SysMemUserForUser", 0xA291F107u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            ctx.set_gpr(2, kernel.sysmem().max_free_memory());
        });
}

} // namespace p3p3ds::hle
