from pathlib import Path
import sys
cpp,hpp=map(Path,sys.argv[1:])
s=cpp.read_text();old=s
def rep(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a[:120]);s=s.replace(a,b,1)
rep('if (prim == ge::Prim::Points || prim == ge::Prim::Lines || prim == ge::Prim::LineStrip) { ++gpu_stats_.skipped_prims; return; }','if (prim == ge::Prim::Points || prim == ge::Prim::Lines || prim == ge::Prim::LineStrip) { ++v486_skip_[0]; ++gpu_stats_.skipped_prims; return; }')
rep('''        ++gpu_stats_.skipped_prims;
        return;
    }
    if (batch_active_ && target != batch_target_)''','''        ++v486_skip_[1];++gpu_stats_.skipped_prims;
        return;
    }
    if (batch_active_ && target != batch_target_)''')
rep('''    if (textured && tex == nullptr) {
        ++gpu_stats_.skipped_prims;''','''    if (textured && tex == nullptr) {
        ++v486_skip_[2];++gpu_stats_.skipped_prims;''')
rep('if (need > kIndexBytes) { ++gpu_stats_.skipped_prims; return; }','if (need > kIndexBytes) { ++v486_skip_[3];v486_skip_[8]=std::max<std::uint64_t>(v486_skip_[8],need);++gpu_stats_.skipped_prims; return; }')
rep('if (out == nullptr) { ++gpu_stats_.skipped_prims; return; }','if (out == nullptr) { ++v486_skip_[4];++gpu_stats_.skipped_prims; return; }')
rep('if (n * stride > transient_vertex_bytes_) { ++gpu_stats_.skipped_prims; return; }','if (n * stride > transient_vertex_bytes_) { ++v486_skip_[5];v486_skip_[9]=std::max<std::uint64_t>(v486_skip_[9],std::uint64_t(n)*stride);++gpu_stats_.skipped_prims; return; }')
rep('            if (block == nullptr) { ++gpu_stats_.skipped_prims; return; }','            if (block == nullptr) { ++v486_skip_[6];++gpu_stats_.skipped_prims; return; }')
rep('        if (block == nullptr) { ++gpu_stats_.skipped_prims; return; }','        if (block == nullptr) { ++v486_skip_[7];++gpu_stats_.skipped_prims; return; }')
assert s.count('++v486_skip_[')==old.count('++gpu_stats_.skipped_prims')==8
h=hpp.read_text()
a='    std::uint32_t vertex_arena_bytes() const { return vertex_bytes_; }'
assert h.count(a)==1
h=h.replace(a,'    const std::array<std::uint64_t,10>& v486_skip_stats() const { return v486_skip_; }\n'+a,1)
a='    std::uint32_t transient_vertex_bytes_{1u<<20};'
assert h.count(a)==1
h=h.replace(a,a+'\n    std::array<std::uint64_t,10> v486_skip_{};',1)
cpp.write_text(s);hpp.write_text(h)
print('V486 all eight original skip sites enumerated; no draw behavior altered')
