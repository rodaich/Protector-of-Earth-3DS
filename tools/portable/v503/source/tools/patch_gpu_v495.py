"""Optional direct raw vertices using the existing unmodified shader.
Only exact all-float, full position/normal/UV/color layouts; no quantized
shader changes in this first original-game experiment."""
from pathlib import Path
import sys
cpp,hpp=map(Path,sys.argv[1:]);s=cpp.read_text();h=hpp.read_text()
def change(value,a,b):
 assert value.count(a)==1,(a[:120],value.count(a));return value.replace(a,b,1)
def c(a,b):
 global s;s=change(s,a,b)
def q(a,b):
 global h;h=change(h,a,b)
h='#include "psp_raw_vertex_v491.hpp"\n'+h
q('enum class Layout { Screen, Model, Skinned };','enum class Layout { Screen, Model, Skinned, Raw495 };')
q('    C3D_AttrInfo attr_[3]{};','''    C3D_AttrInfo attr_[3]{};
    C3D_AttrInfo raw_attr495_{};
    unsigned raw_stride495_{},raw_count495_{},raw_vtype495_{0xffffffffu};
    std::array<int,2> raw_fixed495_{{-1,-1}};
    unsigned raw_mode495_{}; // 0 off, 1 eligibility census, 2 direct
    struct RawStats495 {std::uint64_t eligible{},vertices{},raw_bytes{},canonical_bytes{},used{},switches{},rejected{},allocation_failures{};} raw_stats495_;
    void configure_raw495(const psp::v491::Plan&,unsigned);''')
q('    std::uint32_t vertex_arena_bytes() const { return vertex_bytes_; }','''    const auto& raw_vertex_stats495()const{return raw_stats495_;}
    unsigned raw_vertex_mode495()const{return raw_mode495_;}
    std::uint32_t vertex_arena_bytes() const { return vertex_bytes_; }''')
c('GpuRenderer::GpuRenderer() {','''GpuRenderer::GpuRenderer() {
    if(FILE* flag=std::fopen("sdmc:/3ds/psp-iso/v495-raw-vertex.flag","rb")){
        const auto mode=std::fgetc(flag);std::fclose(flag);
        raw_mode495_=mode=='A'?1u:mode=='P'?2u:0u;
    }''')
c('void GpuRenderer::use_buffer(Layout layout) {','''void GpuRenderer::configure_raw495(const psp::v491::Plan& plan,unsigned vtype) {
    if(raw_vtype495_==vtype)return;
    // Pending previous-format batch was submitted before installing this plan.
    raw_stride495_=plan.stride;raw_count495_=plan.count;raw_vtype495_=vtype;
    AttrInfo_Init(&raw_attr495_);raw_fixed495_.fill(-1);
    bool weights[2]{false,false};
    for(unsigned i=0;i<plan.count;++i){
        const auto a=plan.attrs[i];
        const auto fmt=a.fmt==psp::v491::Format::F32?GPU_FLOAT:GPU_UNSIGNED_BYTE;
        AttrInfo_AddLoader(&raw_attr495_,a.shader_reg,fmt,a.count);
        if(a.shader_reg>=4u)weights[a.shader_reg-4u]=true;
    }
    for(unsigned j=0;j<2;++j)if(!weights[j])raw_fixed495_[j]=AttrInfo_AddFixed(&raw_attr495_,4+j);
    attr_valid_=false;
}
void GpuRenderer::use_buffer(Layout layout) {
    if(layout==Layout::Raw495){
        if(attr_valid_&&attr_bound_==layout)return;
        C3D_SetAttrInfo(&raw_attr495_);C3D_BufInfo raw;BufInfo_Init(&raw);
        std::uint64_t permutation=0;
        for(unsigned i=0;i<raw_count495_;++i)permutation|=std::uint64_t(i)<<(4u*i);
        BufInfo_Add(&raw,arena_,raw_stride495_,raw_count495_,permutation);C3D_SetBufInfo(&raw);
        for(auto id:raw_fixed495_)if(id>=0)C3D_FixedAttribSet(id,0.f,0.f,0.f,0.f);
        attr_bound_=layout;attr_valid_=true;return;
    }''')
c('''    const std::uint32_t stride = skinned ? sizeof(ShaderVertex) : static_cast<std::uint32_t>(offsetof(ShaderVertex, w));
    if (n * stride > transient_vertex_bytes_)''','''    const std::uint32_t normal_stride495=skinned ? sizeof(ShaderVertex) : static_cast<std::uint32_t>(offsetof(ShaderVertex, w));
    psp::v491::Plan raw_plan495{};
    const std::uint8_t* raw_source495=nullptr;
    if(raw_mode495_ && layout.pos_format==3u&&layout.normal_format==3u&&layout.uv_format==3u&&
       layout.color_format==7u&&(!layout.weights||layout.weight_format==3u)&&
       (!layout.weights||layout.weights==4u||layout.weights==8u)&&layout.morphs==1u&&!layout.through&&
       std::uint64_t(n)*normal_stride495<=transient_vertex_bytes_){
        raw_plan495=psp::v491::plan(layout);
        if(raw_plan495.valid&&std::uint64_t(n)*layout.size<=0xffffffffu&&
           std::uint64_t(vertex_address)+std::uint64_t(lo)*layout.size<=0xffffffffu){
            raw_source495=static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(vertex_address+lo*layout.size,n*layout.size);
            if(raw_source495){
                ++raw_stats495_.eligible;raw_stats495_.vertices+=n;
                raw_stats495_.raw_bytes+=std::uint64_t(n)*layout.size;
                raw_stats495_.canonical_bytes+=std::uint64_t(n)*normal_stride495;
            }else ++raw_stats495_.rejected;
        }
    }
    const bool raw495=raw_mode495_==2u&&raw_source495;
    const auto vtype495=r24(regs,0x12);
    if(batch_active_&&((batch_layout_==Layout::Raw495)!=raw495||
       (raw495&&raw_vtype495_!=vtype495))){
        flush_batch();start=true;++raw_stats495_.switches;
    }
    if(raw495)configure_raw495(raw_plan495,vtype495);
    const std::uint32_t stride=raw495?raw_plan495.stride:normal_stride495;
    if (n * stride > transient_vertex_bytes_)''')
c('    if (resident_geometry_ && vertex_cache_enabled_ && layout.morphs <= 1u && n <= psp::v35::max_vertices) {','    if (!raw495 && resident_geometry_ && vertex_cache_enabled_ && layout.morphs <= 1u && n <= psp::v35::max_vertices) {')
c('    if (resident_offset==psp::v35::invalid && large_geometry_ && vertex_cache_enabled_ &&','    if (!raw495 && resident_offset==psp::v35::invalid && large_geometry_ && vertex_cache_enabled_ &&')
c('''    if (resident_offset != psp::v35::invalid) {
        close_run();''','''    if(raw495){
        close_run();
        auto* block=static_cast<std::uint8_t*>(alloc_linear(n*stride,stride));
        if(!block){++raw_stats495_.allocation_failures;++gpu_stats_.skipped_prims;return;}
        std::memcpy(block,raw_source495,n*stride);
        const auto first=static_cast<std::uint32_t>(block-arena_)/stride;
        if(!isize)sequential53(first);
        else ge::append_triangles(prim,count,[&](std::uint32_t i){
            return static_cast<std::uint16_t>(first+index_at(i)-lo);
        },tri);
        ++raw_stats495_.used;
    }else if (resident_offset != psp::v35::invalid) {
        close_run();''')
c('        batch_layout_ = skinned ? Layout::Skinned : Layout::Model;','        batch_layout_ = raw495?Layout::Raw495:(skinned ? Layout::Skinned : Layout::Model);')
cpp.write_text(s);hpp.write_text(h)
print('V495 actual renderer optional direct float raw VBO path, exact fallback')
