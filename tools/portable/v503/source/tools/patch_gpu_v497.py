from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
t=one(t,'    unsigned raw_mode495_{};','    bool raw_resident497_{};\n    unsigned raw_mode495_{};')
t=one(t,'    unsigned raw_vertex_mode495()const{return raw_mode495_;}','    unsigned raw_vertex_mode495()const{return raw_mode495_;}\n    bool raw_resident497()const{return raw_resident497_;}')
s=one(s,'GpuRenderer::GpuRenderer() {','''GpuRenderer::GpuRenderer() {
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v497-raw-resident.flag","rb")){
        raw_resident497_=std::fgetc(f)=='P';std::fclose(f);
    }''')
s=one(s,'''        auto* block=static_cast<std::uint8_t*>(alloc_linear(n*stride,stride));
        if(!block){++raw_stats495_.allocation_failures;++gpu_stats_.skipped_prims;return;}
        std::memcpy(block,raw_source495,n*stride);
        const auto first=static_cast<std::uint32_t>(block-arena_)/stride;''','''        unsigned offset497=psp::v35::invalid;
        if(raw_resident497_&&large_geometry_&&vertex_cache_enabled_&&n>psp::v35::max_vertices&&n<=psp::v38::max_vertices&&n*stride<=psp::v38::max_raw){
            offset497=large_geometry_->get({vertex_address+lo*layout.size,vtype495|psp::v38::raw_vertex_marker497,n,0u,n*stride},
                raw_source495,arena_,stride,[&](std::uint8_t* out){std::memcpy(out,raw_source495,n*stride);});
        }
        if(offset497==psp::v35::invalid){
            auto* block=static_cast<std::uint8_t*>(alloc_linear(n*stride,stride));
            if(!block){++raw_stats495_.allocation_failures;++gpu_stats_.skipped_prims;return;}
            std::memcpy(block,raw_source495,n*stride);offset497=static_cast<unsigned>(block-arena_);
        }
        const auto first=offset497/stride;''')
c.write_text(s);h.write_text(t)
print('V497 raw VBO resident optional; exact GPU bytes compared')
