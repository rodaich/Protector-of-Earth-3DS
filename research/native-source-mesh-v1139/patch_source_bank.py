"""Audit PC-prepared source mesh records against live original draw and optionally reuse exact indexed triangle lists. Nonindexed fast paths unchanged."""
from pathlib import Path
import sys
m,g=map(Path,sys.argv[1:3]);s=g.read_text();a='#include "psp_geometry_origin_v1131.hpp"';assert s.count(a)==1;s=s.replace(a,a+'\n#include "psp_source_mesh_bank_v1132.hpp"',1)
a='''    const std::uint32_t n = hi - lo + 1u;
    if(psp::v1131::capture.active()){''';b='''    const std::uint32_t n = hi - lo + 1u;
    const psp::v1132::Record* prepared1132=nullptr;
    if(psp::v1132::bank.mode&&!psp::v1132::bank.revoked()){
        const auto addr=std::uint64_t(vertex_address)+std::uint64_t(lo)*layout.size;
        const auto rn=std::uint64_t(n)*layout.size,in=std::uint64_t(count)*isize;
        if(n&&hi>=lo&&layout.morphs==1u&&addr<=0xffffffffu&&rn&&rn<=131072u&&in<=131072u&&addr+rn<=0x100000000ull){
            const auto* raw=static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(static_cast<std::uint32_t>(addr),static_cast<std::uint32_t>(rn));
            prepared1132=psp::v1132::bank.lookup({r24(regs,0x12),layout.size,n,count,static_cast<std::uint32_t>(prim),lo,isize,layout.weights},raw,static_cast<std::size_t>(rn),ip,static_cast<std::size_t>(in));
            if(prepared1132){
                bool ok=psp::v1132::bank.plan_equal(*prepared1132,psp::v491::plan(layout));
                if(psp::v1132::bank.mode==1u||(psp::v1132::bank.stats().hits&63u)==1u){
                    unsigned k=0;
                    ge::append_triangles(prim,count,[&](std::uint32_t j){return isize?index_at(j)-lo:j;},[&](unsigned a,unsigned b,unsigned c){
                        for(auto x:{a,b,c}){if(k>=prepared1132->tri_n||psp::v1132::bank.triangle(*prepared1132,k)!=x)ok=false;++k;}
                    });
                    ok=ok&&k==prepared1132->tri_n;psp::v1132::bank.audit(ok);
                }else if(!ok)psp::v1132::bank.audit(false);
                if(!ok)prepared1132=nullptr;
            }
        }
    }
    if(psp::v1131::capture.active()){''';assert s.count(a)==1;s=s.replace(a,b,1)
for a,b in [('''        else ge::append_triangles(prim,count,[&](std::uint32_t i){
            return static_cast<std::uint16_t>(first+index_at(i)-lo);
        },tri);''','''        else if(!prepared1132||!psp::v1132::bank.emit(*prepared1132,first,tri)) ge::append_triangles(prim,count,[&](std::uint32_t i){
            return static_cast<std::uint16_t>(first+index_at(i)-lo);
        },tri);'''),('''        else ge::append_triangles(prim,count,[&](std::uint32_t i) {
            return static_cast<std::uint16_t>(first+(isize ? index_at(i)-lo : i));
        },tri);''','''        else if(!prepared1132||!psp::v1132::bank.emit(*prepared1132,first,tri)) ge::append_triangles(prim,count,[&](std::uint32_t i) {
            return static_cast<std::uint16_t>(first+(isize ? index_at(i)-lo : i));
        },tri);'''),('''        ge::append_triangles(prim, count, [&](std::uint32_t i) { return static_cast<std::uint16_t>(first + index_at(i) - lo); }, tri);''','''        if(!prepared1132||!psp::v1132::bank.emit(*prepared1132,first,tri)) ge::append_triangles(prim, count, [&](std::uint32_t i) { return static_cast<std::uint16_t>(first + index_at(i) - lo); }, tri);''')]:assert s.count(a)==1,(a,s.count(a));s=s.replace(a,b,1)
g.write_text(s)
s=m.read_text();a='#include "psp_geometry_origin_v1131.hpp"';assert s.count(a)==1;s=s.replace(a,a+'\n#include "psp_source_mesh_bank_v1132.hpp"',1)
a='            gpu30->set_texture_identity_budget(static_cast<std::size_t>(snapshot_budget));';b='''            if(FILE*flag=std::fopen(PSP_REPORT_ROOT "/v1132-source-mesh.flag","rb")){
                const int mode=std::fgetc(flag);std::fclose(flag);
                const auto budget=std::min<std::uint64_t>(2ull<<20,snapshot_budget);
                if((mode=='A'||mode=='P')&&psp::v1132::bank.load(PSP_REPORT_ROOT "/source-mesh-v1132.bin",runtime_boot_sha256,static_cast<std::size_t>(budget))){
                    psp::v1132::bank.mode=mode=='A'?1u:2u;snapshot_budget-=psp::v1132::bank.stats().bytes;
                    write_boot_report("v1132-source-mesh","Source-backed mesh bank loaded within shared budget");
                }else write_boot_report("v1132-source-mesh","Refused unavailable/invalid bank or memory budget");
            }
'''+a;assert s.count(a)==1;s=s.replace(a,b,1)
a='if(psp::v1131::capture.armed.load()){const bool ok=';assert s.count(a)==1;s=s.replace(a,'if(psp::v1132::bank.mode){if(auto*f=std::fopen(PSP_REPORT_ROOT "/v1132-source-mesh.txt","wb")){psp::v1132::bank.report(f);std::fclose(f);}}\n        '+a,1);m.write_text(s)
