from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
t=one(t,'#include "psp_deferred_arrays_v517.hpp"','#include "psp_deferred_arrays_v517.hpp"\n#include "psp_index_compact_v522.hpp"')
t=one(t,'    unsigned arrays_mode517()const{return arrays_mode517_;}','    bool compact_mode522()const{return compact522_;}\n    bool physical_budget523()const{return physical_budget523_;}\n    const psp::v522::Stats& compact_stats522()const{return compact_stats522_;}\n    unsigned arrays_mode517()const{return arrays_mode517_;}')
t=one(t,'    unsigned arrays_mode517_{};','    bool compact522_{},physical_budget523_{};\n    std::uint64_t logical_frame523_{};\n    psp::v522::Cursor index_cursor522_{};\n    psp::v522::Stats compact_stats522_{};\n    unsigned arrays_mode517_{};')
s=one(s,'    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v517-single-array.flag","rb")){const auto m=std::fgetc(f);arrays_mode517_=m==\'L\'?1u:m==\'A\'?2u:0u;std::fclose(f);}', '''    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v517-single-array.flag","rb")){const auto m=std::fgetc(f);arrays_mode517_=m=='L'?1u:m=='A'?2u:0u;std::fclose(f);}
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v522-index-compact.flag","rb")){const int m=std::fgetc(f);compact522_=arrays_mode517_&&(m=='P'||m=='F');physical_budget523_=compact522_&&m=='F';std::fclose(f);}''')
s=one(s,'    index_used_ = 0;','    index_used_ = 0;\n    index_cursor522_.reset();\n    logical_frame523_=0;')
s=one(s,'    if (index_used_ != 0u) GSPGPU_FlushDataCache(arena_ + vertex_bytes_, index_used_);','''    // Logical index budget and all original flush/batch decisions remain.
    // Flush only bytes actually reserved by indexed draws.
    const auto logical522=physical_budget523_?logical_frame523_:static_cast<std::uint64_t>(index_used_);
    ++compact_stats522_.frame_count;compact_stats522_.logical_bytes+=logical522;
    compact_stats522_.physical_bytes+=index_cursor522_.physical;
    compact_stats522_.skipped_bytes+=logical522-index_cursor522_.physical;
    if(index_cursor522_.physical!=0u){++compact_stats522_.flush_calls;GSPGPU_FlushDataCache(arena_+vertex_bytes_,index_cursor522_.physical);}''')
s=one(s,'auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_used_);','auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_cursor522_.physical);')
s=one(s,'    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_); // logical index reservation retained\n    index_used_ += (count * 2u + 3u) & ~3u;','''    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_cursor522_.physical);
    const auto reservation522=psp::v522::Cursor::bytes(count);
    if(physical_budget523_)logical_frame523_+=reservation522;
    else index_used_+=reservation522; // conservative original logical reservation
    index_cursor522_.commit(count,use_array517,compact522_);
    // Optional F: capacity decisions use the actual bounded cursor, while
    // prospective pending indices still reserve the full possible batch.
    if(physical_budget523_)index_used_=index_cursor522_.physical;
    if(use_array517&&compact522_)++compact_stats522_.array_reservations;''')
s=one(s,'auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_) + batch_index_count_;','auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_cursor522_.physical) + batch_index_count_;')
s=one(s,'auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_used_)+batch_index_count_;','auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_cursor522_.physical)+batch_index_count_;')
# Instrument actual logical index capacity flushes; retain exact decisions.
s=one(s,'if (batch_active_ && index_used_ + batch_index_count_ * 2u + need > kIndexBytes) flush_batch();','if (batch_active_ && index_used_ + batch_index_count_ * 2u + need > kIndexBytes){++compact_stats522_.batch_capacity_flushes;flush_batch();}')
s=one(s,'            if (need > kIndexBytes) { ++v486_skip_[3];v486_skip_[8]=std::max<std::uint64_t>(v486_skip_[8],need);++gpu_stats_.skipped_prims; return; }\n            flush_frame();','            if (need > kIndexBytes) { ++v486_skip_[3];v486_skip_[8]=std::max<std::uint64_t>(v486_skip_[8],need);++gpu_stats_.skipped_prims; return; }\n            ++compact_stats522_.capacity_flushes;flush_frame();')
# Assert no other actual index pointer remains logical; existing capacity checks untouched.
assert 'arena_ + vertex_bytes_, index_used_' not in s and 'arena_ + vertex_bytes_ + index_used_' not in s and 'arena_+vertex_bytes_+index_used_' not in s
c.write_text(s);h.write_text(t);print('V522 actual compact index cursor, original logical decisions retained')
