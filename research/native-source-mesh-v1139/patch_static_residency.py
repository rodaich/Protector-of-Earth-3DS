"""Preload exact static source-backed large raw meshes in reserved resident arena prefix.
No extra linear allocation, original batch path and dynamic uniforms remain unchanged."""
from pathlib import Path
import sys
bank,pool,main,gpu,hdr=map(Path,sys.argv[1:6])
def one(s,a,b):
 assert s.count(a)==1,(a,s.count(a));return s.replace(a,b,1)
s=bank.read_text();s=one(s,'std::size_t attrs_at{},raw_at{},idx_at{},tri_at{};','std::size_t attrs_at{},raw_at{},idx_at{},tri_at{};std::uint32_t resident_offset{~0u};');s=one(s,'prepared_draws{},prepared_triangles{};std::size_t entries{},bytes{};','prepared_draws{},prepared_triangles{},resident_draws{},resident_bytes_avoided{},heavy_resident_draws{},heavy_resident_bytes{};std::size_t entries{},bytes{},resident_records{},resident_bytes{};')
s=one(s,'unsigned mode{}; // 0 disabled, 1 audit, 2 exact prepared indices (original fallback retained)','unsigned mode{}; // 1 A audit,2 P indexed,3 R resident audit,4 O loaded baseline,5 S fast resident\n bool audit_mode()const noexcept{return mode==1u||mode==3u;}')
s=one(s,'if(!mode||revoked_||records_.empty()||!raw||(!idx&&in))return nullptr;','if(!mode||mode==4u||revoked_||records_.empty()||!raw||(!idx&&in))return nullptr;')
a=' const Record*lookup(const Key&k';b=''' template<class Reserve,class Copy>bool prepare_resident(unsigned base,unsigned limit,unsigned cap,Reserve&&reserve,Copy&&copy)noexcept{
  if(records_.empty()||base>=limit||cap<1u)return false;
  std::uint64_t top=base;unsigned placed=0;
  for(auto&r:records_){r.resident_offset=~0u;const auto&k=r.key;
   if(k.isize||k.stride<12u||k.stride>68u||(k.stride&3u)||(!(k.n>1024u||r.raw_n>32768u)))continue;
   const auto at=(top+k.stride-1u)/k.stride*k.stride;const auto end=at+r.raw_n;
   if(end>std::uint64_t(base)+cap||end>limit||end>std::uint64_t(k.stride)*65536u)continue;
   r.resident_offset=static_cast<unsigned>(at);top=end;++placed;
  }
  if(!placed||!reserve(static_cast<unsigned>(top))){for(auto&r:records_)r.resident_offset=~0u;return false;}
  for(const auto&r:records_)if(r.resident_offset!=~0u)copy(r.resident_offset,at(r.raw_at),r.raw_n);
  stats_.resident_records=placed;stats_.resident_bytes=top-base;return true;
 }
 unsigned resident(const Record&r,bool heavy)noexcept{
  if((mode!=3u&&mode!=5u)||revoked_||r.resident_offset==~0u)return ~0u;
  ++stats_.resident_draws;stats_.resident_bytes_avoided+=r.raw_n;if(heavy){++stats_.heavy_resident_draws;stats_.heavy_resident_bytes+=r.raw_n;}return r.resident_offset;
 }
 const Record*lookup(const Key&k''';s=one(s,a,b)
a='prepared_triangles=%llu\\n",mode';b='prepared_triangles=%llu resident_records=%zu resident_bytes=%zu resident_draws=%llu resident_bytes_avoided=%llu heavy_resident_draws=%llu heavy_resident_bytes=%llu\\n",mode';s=one(s,a,b);a='(unsigned long long)stats_.prepared_triangles);';b='(unsigned long long)stats_.prepared_triangles,stats_.resident_records,stats_.resident_bytes,(unsigned long long)stats_.resident_draws,(unsigned long long)stats_.resident_bytes_avoided,(unsigned long long)stats_.heavy_resident_draws,(unsigned long long)stats_.heavy_resident_bytes);';s=one(s,a,b);bank.write_text(s)
s=pool.read_text();s=one(s,'unsigned count=0,used=0,top=first,dirty=v35::invalid;','unsigned base_=first,count=0,used=0,top=first,dirty=v35::invalid;');s=one(s,'const auto top_limit=first+(v35::expanded_bytes-first)/8u;','const auto top_limit=base_+(v35::expanded_bytes-base_)/8u;');s=one(s,'new_top=first;','new_top=base_;');s=one(s,'l.offset>=first&&','l.offset>=base_&&');s=one(s,'count=used=0;top=first;','count=used=0;top=base_;');s=one(s,'    struct Lease1069 {','''    bool reserve_source_prefix1133(unsigned end)noexcept{
        if(active||count||used||top!=first||base_!=first||end<first||end>v35::expanded_bytes)return false;
        base_=top=end;return true;
    }
    struct Lease1069 {''');pool.write_text(s)
s=hdr.read_text();s=one(s,'    bool load_native_geometry(','    bool prepare_source_mesh1133();\n    bool load_native_geometry(');hdr.write_text(s)
s=gpu.read_text();a='void GpuRenderer::draw_model(';b='''bool GpuRenderer::prepare_source_mesh1133(){
#ifdef PSP_GE_V55
    if(!arena_||!large_geometry_||vertex_bytes_!=psp::v35::expanded_bytes||raw_mode495_!=2u)return false;
    return psp::v1132::bank.prepare_resident(psp::v35::ResidentGeometry::used_end(),vertex_bytes_,256u*1024u,
        [&](unsigned end){return large_geometry_->reserve_source_prefix1133(end);},
        [&](unsigned at,const std::uint8_t*p,unsigned bytes){std::memcpy(arena_+at,p,bytes);GSPGPU_FlushDataCache(arena_+at,bytes);});
#else
    return false;
#endif
}

void GpuRenderer::draw_model(''';s=one(s,a,b)
s=one(s,'if(psp::v1132::bank.mode&&!psp::v1132::bank.revoked()){','if(psp::v1132::bank.mode&&psp::v1132::bank.mode!=4u&&!psp::v1132::bank.revoked()&&(psp::v1132::bank.mode!=5u||(!isize&&(n>1024u||std::uint64_t(n)*layout.size>32768u)))){')
s=one(s,'if(psp::v1132::bank.mode==1u||(psp::v1132::bank.stats().hits&63u)==1u){','if(psp::v1132::bank.audit_mode()||(psp::v1132::bank.stats().hits&63u)==1u){')
a='''        unsigned offset497=psp::v35::invalid;
        if(raw_resident497_&&large_geometry_''';b='''        unsigned offset497=psp::v35::invalid;
        if(prepared1132&&raw495&&!isize){const auto v=psp::v1131::capture.frame.load(std::memory_order_relaxed);offset497=psp::v1132::bank.resident(*prepared1132,v>=12960u&&v<14160u);}
        if(offset497==psp::v35::invalid&&raw_resident497_&&large_geometry_''';s=one(s,a,b);gpu.write_text(s)
s=main.read_text();s=one(s,"if((mode=='A'||mode=='P')&&psp::v1132::bank.load", "if((mode=='A'||mode=='P'||mode=='R'||mode=='O'||mode=='S')&&psp::v1132::bank.load")
s=one(s,"psp::v1132::bank.mode=mode=='A'?1u:2u;snapshot_budget-=psp::v1132::bank.stats().bytes;", "psp::v1132::bank.mode=mode=='A'?1u:mode=='P'?2u:mode=='R'?3u:mode=='O'?4u:5u;snapshot_budget-=psp::v1132::bank.stats().bytes;\n                    const bool placed=gpu30->prepare_source_mesh1133();write_boot_report(\"v1133-static-resident\",placed?\"exact source meshes preloaded in existing arena prefix\":\"resident prefix refused; original path retained\");")
main.write_text(s)
