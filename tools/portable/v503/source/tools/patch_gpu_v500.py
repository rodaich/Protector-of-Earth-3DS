"""Bound all linear vertex allocations by their real 16-bit index range.

Canonical 28+ byte strides already satisfy the arena invariant. Smaller
quantized raw vertices can exceed 65536 entries before the byte arena fills.
Use the exact same existing flush path, with a stride-specific byte ceiling.
"""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
a='''    if (bytes > transient_vertex_bytes_) return nullptr;
    std::uint32_t at = (arena_used_ + align - 1u) / align * align;
    if (at + bytes > transient_vertex_bytes_) {'''
b='''    if (!align) return nullptr;
    const auto limit500=static_cast<std::uint32_t>(std::min<std::uint64_t>(
        transient_vertex_bytes_,std::uint64_t(align)*65536u));
    if (bytes > limit500) return nullptr;
    std::uint32_t at = (arena_used_ + align - 1u) / align * align;
    if (at + bytes > limit500) {'''
assert s.count(a)==1
p.write_text(s.replace(a,b,1))
print('V500 vertex arena bounded by both bytes and 16-bit indices')
