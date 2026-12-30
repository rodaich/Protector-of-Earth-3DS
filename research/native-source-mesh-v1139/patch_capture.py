from pathlib import Path
import sys
m,g=map(Path,sys.argv[1:3]);s=g.read_text();a='#include "psp_frame_pair_v1063.hpp"';assert s.count(a)==1;s=s.replace(a,a+'\n#include "psp_geometry_origin_v1131.hpp"',1)
a='''    const std::uint32_t n = hi - lo + 1u;
    if(psp::v1063::capture.active.load(std::memory_order_relaxed)){''';b='''    const std::uint32_t n = hi - lo + 1u;
    if(psp::v1131::capture.active()){
        const auto addr=std::uint64_t(vertex_address)+std::uint64_t(lo)*layout.size;
        const auto bytes=std::uint64_t(n)*layout.size,idxbytes=std::uint64_t(count)*isize;
        const bool safe=n&&hi>=lo&&addr<=0xffffffffu&&bytes&&bytes<=131072u&&idxbytes<=131072u&&addr+bytes<=0x100000000ull;
        const auto*raw=safe?static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(static_cast<std::uint32_t>(addr),static_cast<std::uint32_t>(bytes)):nullptr;
        const psp::v1131::Shape shp{r24(regs,0x12),layout.size,n,count,static_cast<std::uint32_t>(prim),lo,isize,layout.weights,layout.morphs};
        psp::v1131::capture.observe(shp,raw,safe?static_cast<std::size_t>(bytes):0u,ip,safe?static_cast<std::size_t>(idxbytes):0u);
    }
    if(psp::v1063::capture.active.load(std::memory_order_relaxed)){''';assert s.count(a)==1;s=s.replace(a,b,1);g.write_text(s)
s=m.read_text();a='#include "psp_native_switch_v1128.hpp"';assert s.count(a)==1;s=s.replace(a,a+'\n#include "psp_geometry_origin_v1131.hpp"',1)
a='if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1121-split-graphics-root.flag","rb"))';assert s.count(a)==1;s=s.replace(a,'if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1131-geometry-origin.flag","rb")){psp::v1131::capture.armed.store(true);std::fclose(f);}\n        '+a,1)
a='++guest_vblanks;';assert s.count(a)==1;s=s.replace(a,a+'\n            psp::v1131::capture.frame.store(static_cast<std::uint32_t>(guest_vblanks),std::memory_order_relaxed);',1)
a='if(psp::v1063::capture.enabled()){psp::v1063::capture.stop();';assert s.count(a)==1;s=s.replace(a,'if(psp::v1131::capture.armed.load()){const bool ok=psp::v1131::capture.dump(PSP_REPORT_ROOT "/v1131-geometry-origin.bin");write_boot_report("v1131-geometry-origin",ok?"private exact raw geometry capture closed":"capture write failed");}\n        '+a,1);m.write_text(s)
