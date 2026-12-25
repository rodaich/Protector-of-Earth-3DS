"""Optional bounded multi-strip bridge; conservative fallback and physical budget."""
from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:120],v.count(a));return v.replace(a,b,1)
t=one(t,'#include "psp_strip_census_v533.hpp"','#include "psp_strip_census_v533.hpp"\n#include "psp_strip_plan_v536.hpp"\n#include "psp_bridge_stats_v539.hpp"')
t=one(t,'    bool census_mode533()const{return census533_;}','    bool bridge_mode539()const{return bridge539_;}\n    const psp::v539::Stats& bridge_stats539()const{return bridge_stats539_;}\n    bool census_mode533()const{return census533_;}')
t=one(t,'    bool census533_{};','    bool bridge539_{};\n    psp::v536::Plan bridge_plan539_{};\n    psp::v539::Stats bridge_stats539_{};\n    void materialize_bridge539();\n    bool census533_{};')
a='    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v522-index-compact.flag","rb")){const int m=std::fgetc(f);compact522_=arrays_mode517_&&(m==\'P\'||m==\'F\');physical_budget523_=compact522_&&m==\'F\';std::fclose(f);}'
s=one(s,a,a+'''
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v539-strip-bridge.flag","rb")){
        bridge539_=(std::fgetc(f)=='P'&&physical_budget523_&&arrays_mode517_==2);std::fclose(f);
    }''')
# Materialization is safe because the original logical capacity checks
# remain unchanged. For a first-only plan, the original V517 fallback owns
# that single deferred primitive, so only reset the census plan.
a='// Submit the pending batch of model draws (one triangle list).\nvoid GpuRenderer::flush_batch() {'
s=one(s,a,'''void GpuRenderer::materialize_bridge539(){
    if(bridge_plan539_.count()<2){bridge_plan539_.reset();return;}
    auto* out=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_cursor522_.physical);
    const auto cap=(kIndexBytes-index_cursor522_.physical)/sizeof(std::uint16_t);
    const auto got=bridge_plan539_.emit_original(out,cap,psp::v53::emit);
    // Cannot fail if the preexisting original index capacity proof holds.
    // Fail closed on a violated invariant instead of submitting stale indices.
    if(got!=bridge_plan539_.logical()||got!=batch_index_count_){
        ++bridge_stats539_.failures;svcBreak(USERBREAK_PANIC);return;
    }
    ++bridge_stats539_.fallbacks;bridge_stats539_.fallback_words+=got;++arrays_stats517_.materialized;
    bridge_plan539_.reset();
}
// Submit the pending batch of model draws (one triangle list or exact strip).
void GpuRenderer::flush_batch() {''')
a='    const bool use_array517=arrays_pending517_.active()&&arrays_pending517_.indices==count;\n    if(!use_array517)materialize_arrays517();\n    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_cursor522_.physical);'
b='''    const bool use_array517=arrays_pending517_.active()&&arrays_pending517_.indices==count;
    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_cursor522_.physical);
    unsigned bridge_words539=0;
    if(bridge539_&&bridge_plan539_.can_compact()&&bridge_plan539_.logical()==count&&!use_array517){
        const auto cap=(kIndexBytes-index_cursor522_.physical)/sizeof(std::uint16_t);
        bridge_words539=bridge_plan539_.emit_compact(dst,cap);
        if(bridge_words539==bridge_plan539_.compact()){
            ++bridge_stats539_.batches;bridge_stats539_.spans+=bridge_plan539_.count();
            bridge_stats539_.logical_words+=count;bridge_stats539_.physical_words+=bridge_words539;
            bridge_stats539_.saved_words+=count-bridge_words539;
            bridge_stats539_.saved_bytes+=psp::v522::Cursor::bytes(count)-psp::v522::Cursor::bytes(bridge_words539);bridge_plan539_.reset();
        }else{
            ++bridge_stats539_.failures;bridge_words539=0;bridge539_=false;
        }
    }
    if(!bridge_words539){materialize_bridge539();if(!use_array517)materialize_arrays517();}'''
s=one(s,a,b)
s=one(s,'    index_cursor522_.commit(count,use_array517,compact522_);','    index_cursor522_.commit(bridge_words539?bridge_words539:count,use_array517,compact522_);')
s=one(s,'    }else C3D_DrawElements(GPU_TRIANGLES, static_cast<int>(count), C3D_UNSIGNED_SHORT, dst);','    }else if(bridge_words539) C3D_DrawElements(GPU_TRIANGLE_STRIP, static_cast<int>(bridge_words539), C3D_UNSIGNED_SHORT, dst);\n    else C3D_DrawElements(GPU_TRIANGLES, static_cast<int>(count), C3D_UNSIGNED_SHORT, dst);')
a='        if(census533_)strips533_.other_draw();\n        materialize_arrays517();'
s=one(s,a,'        if(census533_)strips533_.other_draw();\n        if(bridge_plan539_.active())materialize_bridge539();\n        materialize_arrays517();')
a='        if(census533_)strips533_.note(top==psp::v517::Topology::Strip,base,count,batch_index_count_);\n        if(arrays_pending517_.try_first(arrays_mode517_,batch_index_count_,base,count,top)){'
b='''        if(census533_)strips533_.note(top==psp::v517::Topology::Strip,base,count,batch_index_count_);
        if(bridge_plan539_.active()){
            const auto spans=bridge_plan539_.count();
            const bool first_ok=spans!=1||(arrays_pending517_.active()&&arrays_pending517_.indices==batch_index_count_);
            if(bridge539_&&first_ok&&top==psp::v517::Topology::Strip&&bridge_plan539_.append(base,count,batch_index_count_)){
                if(spans==1)arrays_pending517_.reset();
                const auto n=(count-2u)*3u;batch_index_count_+=n;triangles+=n/3;++psp::v53::draws;return;
            }
            materialize_bridge539();
        }
        if(arrays_pending517_.try_first(arrays_mode517_,batch_index_count_,base,count,top)){
            if(bridge539_&&top==psp::v517::Topology::Strip)bridge_plan539_.append(base,count,0);'''
s=one(s,a,b)
# Reset plan explicitly on new frame; no deferred data may cross flush_frame.
s=one(s,'    index_cursor522_.reset();','    index_cursor522_.reset();\n    bridge_plan539_.reset();')
c.write_text(s);h.write_text(t)
print('V539 optional bounded packed strips with exact original list fallback')
