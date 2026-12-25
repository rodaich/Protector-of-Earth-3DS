from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
def cpp(a,b):
 global s;s=one(s,a,b)
def hpp(a,b):
 global t;t=one(t,a,b)
hpp('#include "psp_raw_policy_v504.hpp"','#include "psp_raw_policy_v504.hpp"\n#include "psp_snapshot_burst_v365.hpp"')
hpp('    unsigned raw_mode495_{};','''    unsigned raw_burst_mode509_{};
    struct RawCopy509{std::uint64_t calls{},bytes{},bulk{},audits{},mismatch{};bool revoked{};} raw_copy509_;
    void raw_copy509(std::uint8_t*,const std::uint8_t*,unsigned)noexcept;
    unsigned raw_mode495_{};''')
hpp('    unsigned raw_vertex_mode495()const{return raw_mode495_;}','''    unsigned raw_vertex_mode495()const{return raw_mode495_;}
    unsigned raw_burst_mode509()const{return raw_burst_mode509_;}
    const RawCopy509& raw_burst_stats509()const{return raw_copy509_;}''')
# Return type must be declared before public accessor, deduced auto avoids forward declaration.
t=t.replace('const RawCopy509& raw_burst_stats509()const','const auto& raw_burst_stats509()const')
cpp('GpuRenderer::GpuRenderer() {','''GpuRenderer::GpuRenderer() {
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v509-raw-burst.flag","rb")){
        const auto m=std::fgetc(f);std::fclose(f);raw_burst_mode509_=m=='A'?1u:m=='P'?2u:0u;
    }''')
cpp('void GpuRenderer::configure_raw495(const psp::v491::Plan& plan,unsigned vtype) {','''void GpuRenderer::raw_copy509(std::uint8_t* dst,const std::uint8_t* src,unsigned n)noexcept{
    if(!raw_burst_mode509_||raw_copy509_.revoked){std::memcpy(dst,src,n);return;}
    ++raw_copy509_.calls;raw_copy509_.bytes+=n;
    raw_copy509_.bulk+=psp::v365::copy_exact(src,dst,n);
    if(raw_burst_mode509_==1u){
        ++raw_copy509_.audits;
        if(std::memcmp(dst,src,n)!=0){++raw_copy509_.mismatch;raw_copy509_.revoked=true;std::memcpy(dst,src,n);}
    }
}
void GpuRenderer::configure_raw495(const psp::v491::Plan& plan,unsigned vtype) {''')
cpp('std::memcpy(out,raw_source495,n*stride);','raw_copy509(out,raw_source495,n*stride);')
cpp('std::memcpy(block,raw_source495,n*stride);','raw_copy509(block,raw_source495,n*stride);')
c.write_text(s);h.write_text(t)
print('V509 optional proven burst transfer for original raw vertex copies')
