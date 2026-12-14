#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace psp::v40 {
// Single guest owner; asynchronous host I/O never writes this RAM directly.
// Mutable pointer exposure permanently revokes the proof for affected pages.
// Epoch 0 means "no proof", including untracked VRAM and overflow.
class MemoryEpoch {
    static constexpr std::size_t page_shift=12, page_size=1u<<page_shift;
    std::vector<std::uint8_t> dirty_, exposed_;
    std::vector<std::uint32_t> epochs_;
    std::size_t bytes_{};
    std::uint32_t clock_{1};
public:
    void init(std::size_t bytes) {
        bytes_=bytes;
        const auto pages=(bytes+page_size-1)/page_size;
        dirty_.assign(pages,1);
        exposed_.assign(pages,0);
        epochs_.assign(pages,0);
        clock_=1;
    }
    std::uint8_t* dirty_data() noexcept {return dirty_.data();}
    template<std::size_t Width>
    static inline __attribute__((always_inline)) void mark_fast(std::uint8_t* dirty,std::size_t offset) noexcept {
        static_assert(Width==1 || Width==2 || Width==4);
        dirty[offset>>page_shift]=1;
        if constexpr(Width>1)
            if((offset&(page_size-1))>page_size-Width)
                dirty[(offset+Width-1)>>page_shift]=1;
    }
    bool valid(std::size_t offset,std::size_t size) const noexcept {
        return size && offset<bytes_ && size<=bytes_-offset;
    }
    void mark(std::size_t offset,std::size_t size) noexcept {
        if(!valid(offset,size)) return;
        for(auto p=offset>>page_shift;p<=((offset+size-1)>>page_shift);++p) dirty_[p]=1;
    }
    void expose(std::size_t offset,std::size_t size) noexcept {
        // Zero-length pointer exposure may be used for an unknown later span.
        if(!size && offset<bytes_) size=bytes_-offset;
        if(!valid(offset,size)) return;
        for(auto p=offset>>page_shift;p<=((offset+size-1)>>page_shift);++p) exposed_[p]=1;
    }
    std::uint32_t token(std::size_t offset,std::size_t size) noexcept {
        if(!valid(offset,size) || clock_==std::numeric_limits<std::uint32_t>::max()) return 0;
        std::uint32_t result=1;
        for(auto p=offset>>page_shift;p<=((offset+size-1)>>page_shift);++p) {
            if(exposed_[p]) return 0;
            if(dirty_[p]) {
                if(clock_==std::numeric_limits<std::uint32_t>::max()-1) {
                    clock_=std::numeric_limits<std::uint32_t>::max();return 0;
                }
                epochs_[p]=++clock_; dirty_[p]=0;
            }
            if(epochs_[p]>result)result=epochs_[p];
        }
        return result;
    }
};
}
