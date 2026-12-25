from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
t=one(t,'    bool indices_mode516()const{return indices516_;}','    unsigned arrays_mode517()const{return arrays_mode517_;}\n    const psp::v517::Stats& arrays_stats517()const{return arrays_stats517_;}\n    bool indices_mode516()const{return indices516_;}')
t=one(t,'    bool indices516_{};','    unsigned arrays_mode517_{};\n    psp::v517::Deferred arrays_pending517_{};\n    psp::v517::Stats arrays_stats517_{};\n    unsigned emit_indices517(std::uint16_t*,unsigned,unsigned,bool,bool);\n    void materialize_arrays517();\n    bool indices516_{};')
t=one(t,'#include "psp_sequential_stm_v516.hpp"','#include "psp_sequential_stm_v516.hpp"\n#include "psp_deferred_arrays_v517.hpp"') if '#include "psp_sequential_stm_v516.hpp"' in t else one(t,'#include "psp_raw_policy_v504.hpp"','#include "psp_raw_policy_v504.hpp"\n#include "psp_deferred_arrays_v517.hpp"')
s=one(s,'    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v516-index-stm.flag","rb"))','    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v517-single-array.flag","rb")){const auto m=std::fgetc(f);arrays_mode517_=m==\'L\'?1u:m==\'A\'?2u:0u;std::fclose(f);}\n    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v516-index-stm.flag","rb"))')
s=one(s,'// Submit the pending batch of model draws (one triangle list).\nvoid GpuRenderer::flush_batch() {','''unsigned GpuRenderer::emit_indices517(std::uint16_t* dst,unsigned base,unsigned count,bool strip,bool fan){
    const auto size=indices516_ ? psp::v516::emit(dst,base,count,strip,fan) : psp::v53::emit(dst,base,count,strip,fan);
    if(indices516_&&count>=32&&base<=65535u&&count<=65536u-base){++indices_calls516_;indices_vertices516_+=count;indices_words516_+=size;}
    return size;
}
void GpuRenderer::materialize_arrays517(){
    if(!arrays_pending517_.active())return;
    // A deferred primitive is always the first one in this batch. The
    // index cursor has already advanced logically, but its prefix was not
    // written. Materialize before any second primitive can append.
    auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_used_);
    const auto saved=arrays_pending517_;
    const auto got=arrays_pending517_.materialize(dst,[this](auto* p,auto base,auto n,auto strip,auto fan){return emit_indices517(p,base,n,strip,fan);});
    if(got!=saved.indices){
        ++arrays_stats517_.materialize_failures;
        psp::v53::emit(dst,saved.first,saved.vertices,saved.topology==psp::v517::Topology::Strip,saved.topology==psp::v517::Topology::Fan);
        arrays_mode517_=0; // revoke all subsequent optimized draws
    }
    ++arrays_stats517_.materialized;
}
// Submit the pending batch of model draws (one triangle list).
void GpuRenderer::flush_batch() {''')
s=one(s,'    const auto count = batch_index_count_;\n    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_); // indices already emitted here','''    const auto count = batch_index_count_;
    const bool use_array517=arrays_pending517_.active()&&arrays_pending517_.indices==count;
    if(!use_array517)materialize_arrays517();
    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_); // logical index reservation retained''')
s=one(s,'    C3D_DrawElements(GPU_TRIANGLES, static_cast<int>(count), C3D_UNSIGNED_SHORT, dst);','''    if(use_array517){
        const auto top=arrays_pending517_.topology;
        const auto prim=top==psp::v517::Topology::Strip?GPU_TRIANGLE_STRIP:top==psp::v517::Topology::Fan?GPU_TRIANGLE_FAN:GPU_TRIANGLES;
        C3D_DrawArrays(prim,static_cast<int>(arrays_pending517_.first),static_cast<int>(arrays_pending517_.vertices));
        ++arrays_stats517_.arrays;arrays_stats517_.indices_avoided+=count;arrays_stats517_.vertices+=arrays_pending517_.vertices;
        if(top==psp::v517::Topology::List)++arrays_stats517_.list;else if(top==psp::v517::Topology::Strip)++arrays_stats517_.strip;else ++arrays_stats517_.fan;
        arrays_pending517_.reset();
    }else C3D_DrawElements(GPU_TRIANGLES, static_cast<int>(count), C3D_UNSIGNED_SHORT, dst);''')
s=one(s,'        auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_) + batch_index_count_;','        materialize_arrays517();\n        auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_) + batch_index_count_;')
a='''        auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_used_)+batch_index_count_;
        const auto size=indices516_ ? psp::v516::emit(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan) : psp::v53::emit(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan);
        if(indices516_&&count>=32&&base<=65535u&&count<=65536u-base){++indices_calls516_;indices_vertices516_+=count;indices_words516_+=size;}
        batch_index_count_+=size;triangles+=size/3;++psp::v53::draws;'''
b='''        const auto top=prim==ge::Prim::TriangleStrip?psp::v517::Topology::Strip:prim==ge::Prim::TriangleFan?psp::v517::Topology::Fan:psp::v517::Topology::List;
        if(arrays_pending517_.try_first(arrays_mode517_,batch_index_count_,base,count,top)){
            const auto size=arrays_pending517_.indices;
            batch_index_count_+=size;triangles+=size/3;++psp::v53::draws;++arrays_stats517_.deferred;return;
        }
        materialize_arrays517();
        auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_used_)+batch_index_count_;
        const auto size=emit_indices517(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan);
        batch_index_count_+=size;triangles+=size/3;++psp::v53::draws;'''
s=one(s,a,b)
c.write_text(s);h.write_text(t)
print('V517 deferred contiguous draw arrays; conservative original index reservation')
