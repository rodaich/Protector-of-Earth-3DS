"""Apply installed-CIA-only heap budgeting and boot memory diagnostics.
Only edits explicit known anchors. Preserves the 3DSX plan on all budgets.
"""
from pathlib import Path
import shutil,sys
root=Path(sys.argv[1]);here=Path(__file__).resolve().parent
def replace(s,a,b):
    if s.count(a)!=1: raise ValueError(f"Expected one anchor {a[:90]!r}, got {s.count(a)}")
    return s.replace(a,b,1)
p=root/'platform/3ds-ben10/main.cpp';s=p.read_text()
if 'psp_cia_heap_v1021.hpp' in s: raise SystemExit('V1021 already applied')
s=replace(s,'#ifdef PSP_V81_EXTENDED_HEAP\n#include "psp_heap_v81.hpp"','#include "psp_cia_heap_v1021.hpp"\n#ifdef PSP_V81_EXTENDED_HEAP\n#include "psp_heap_v81.hpp"')
s=replace(s,'extern char *fake_heap_start;\nextern char *fake_heap_end;','''extern char *fake_heap_start;
extern char *fake_heap_end;
// The generic executable (3DSX) is always untagged. The CIA packager
// sets the sole writable marker in a disposable ELF copy before makerom.
__attribute__((used)) volatile u32 psp_cia_launch_policy_v1021=0x1021CA10u;
static bool v1021_installed=false;
static u32 v1021_layout=0,v1021_available=0,v1021_region_size=0,v1021_region_free=0;
static s64 v1021_commit_max=0,v1021_commit_used=0;
static Result v1021_commit_rc=0,v1021_limit_rc=0,v1021_used_rc=0,v1021_region_rc=0;
static bool v1021_resource_ok=false,v1021_region_ok=false;
''')
s=replace(s,'constexpr u32 app_cap = 72u * MiB;','u32 app_cap = 72u * MiB;')
s=replace(s,'const u32 app_cap=v81_caps.application;','u32 app_cap=v81_caps.application;')
a='''    u32 available = 40u * MiB; // conservative fallback if querying fails
    if (R_SUCCEEDED(svcGetResourceLimit(&limit, CUR_PROCESS_HANDLE))) {
        const Result a = svcGetResourceLimitLimitValues(&maximum, limit, &type, 1);
        const Result b = svcGetResourceLimitCurrentValues(&used, limit, &type, 1);
        svcCloseHandle(limit);
        if (R_SUCCEEDED(a) && R_SUCCEEDED(b) && maximum > used)
            available = static_cast<u32>(maximum - used) & ~0xFFFu;
    }
'''
b='''    u32 available = 40u * MiB; // retain original conservative fallback for 3DSX
    v1021_installed=(psp_cia_launch_policy_v1021==0x1021CA11u);
    v1021_layout=osGetApplicationMemType();
    v1021_commit_rc=svcGetResourceLimit(&limit,CUR_PROCESS_HANDLE);
    if (R_SUCCEEDED(v1021_commit_rc)) {
        v1021_limit_rc=svcGetResourceLimitLimitValues(&maximum,limit,&type,1);
        v1021_used_rc=svcGetResourceLimitCurrentValues(&used,limit,&type,1);
        svcCloseHandle(limit);
        v1021_resource_ok=R_SUCCEEDED(v1021_limit_rc)&&R_SUCCEEDED(v1021_used_rc)&&maximum>used&&used>=0&&maximum-used<=256ll*MiB;
        v1021_commit_max=maximum;v1021_commit_used=used;
        if(v1021_resource_ok)available=psp::v1021::page(static_cast<u32>(maximum-used));
    }
    if(v1021_installed){
        s64 region_used=0;
        v1021_region_size=osGetMemRegionSize(MEMREGION_APPLICATION);
        v1021_region_rc=svcGetSystemInfo(&region_used,0,MEMREGION_APPLICATION);
        v1021_region_ok=R_SUCCEEDED(v1021_region_rc)&&region_used>=0&&
           v1021_region_size>=32u*MiB&&v1021_region_size<=256u*MiB&&
           static_cast<u64>(region_used)<v1021_region_size;
        if(v1021_region_ok)v1021_region_free=psp::v1021::page(v1021_region_size-static_cast<u32>(region_used));
        available=psp::v1021::select_available(40u*MiB,available,v1021_resource_ok,
            v1021_region_free,v1021_region_ok,true);
    }
    v1021_available=available;
'''
s=replace(s,a,b)
s=replace(s,'    linear &= ~0xFFFu;\n    // Reserve GPU/DSP contiguous memory first, before the general heap.','''#ifdef PSP_GENERIC_AOT_PICA200
    const auto cia_plan=psp::v1021::plan(budget,app_cap,linear,v1021_installed);
    app_cap=cia_plan.app_cap;linear=cia_plan.linear;
#ifdef PSP_V81_EXTENDED_HEAP
    if(v1021_installed){v81_app_cap=app_cap;v81_linear_cap=linear;}
#endif
#endif
    linear &= ~0xFFFu;
    // Reserve GPU/DSP contiguous memory first, before the general heap.''')
s=replace(s,'for (; app >= 8u * MiB; app -= 4u * MiB) {','for (; app >= 8u * MiB; app -= (v1021_installed ? MiB : 4u * MiB)) {')
# Add memory log to existing boot stages (not gameplay); no new dynamic objects.
s=replace(s,'void write_boot_report(const char *stage, const char *detail,','''#ifdef PSP_GENERIC_ISO_LAUNCHER
static char v1021_last_stage[96]="before-main";
static bool v1021_boot_finished=false;
static void v1021_memory_row(FILE* file,const char* stage) noexcept {
    const auto info=mallinfo();
    std::fprintf(file,"memory-stage=%s app=%lu linear=%lu used=%lu free_arena=%lu linear_free=%lu\\n",
        stage,(unsigned long)__ctru_heap_size,(unsigned long)__ctru_linear_heap_size,
        (unsigned long)info.uordblks,(unsigned long)info.fordblks,(unsigned long)linearSpaceFree());
}
#endif
void write_boot_report(const char *stage, const char *detail,''')
s=replace(s,'                       const ben10::PspGeC3DStartupContext *ge = nullptr) {','''                       const ben10::PspGeC3DStartupContext *ge = nullptr) {
#ifdef PSP_GENERIC_ISO_LAUNCHER
    if(v1021_installed&&!v1021_boot_finished)
        std::snprintf(v1021_last_stage,sizeof(v1021_last_stage),"%s",stage?stage:"?");
#endif''')
s=replace(s,'        std::fprintf(file, "stage=%s\\ndetail=%s\\n", stage, detail ? detail : "");','''        std::fprintf(file, "stage=%s\\ndetail=%s\\n", stage, detail ? detail : "");
#ifdef PSP_GENERIC_ISO_LAUNCHER
        if(v1021_installed&&!v1021_boot_finished)v1021_memory_row(file,stage);
#endif''')
s=replace(s,'    reset_boot_report();\n#ifdef PSP_V446_GPU_FLUSH','''    reset_boot_report();
#ifdef PSP_GENERIC_ISO_LAUNCHER
    if(v1021_installed){
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/boot-report.txt","a")){
            std::fprintf(f,"stage=v1021-cia-memory\\ndetail=installed=1 layout=%lu available=%lu commit_ok=%u commit_max=%lld commit_used=%lld region_ok=%u region_size=%lu region_free=%lu svc=%08lX/%08lX/%08lX/%08lX\\n",
                (unsigned long)v1021_layout,(unsigned long)v1021_available,unsigned(v1021_resource_ok),
                (long long)v1021_commit_max,(long long)v1021_commit_used,unsigned(v1021_region_ok),
                (unsigned long)v1021_region_size,(unsigned long)v1021_region_free,
                (unsigned long)v1021_commit_rc,(unsigned long)v1021_limit_rc,(unsigned long)v1021_used_rc,(unsigned long)v1021_region_rc);
            v1021_memory_row(f,"after-gfx");std::fclose(f);
        }
    }
#endif
#ifdef PSP_V446_GPU_FLUSH''')
# first completed guest VBlank is the boundary for verbose startup memory samples.
s=replace(s,'            ++guest_vblanks;','''            ++guest_vblanks;
#ifdef PSP_GENERIC_ISO_LAUNCHER
            if(v1021_installed&&guest_vblanks==1u){
                write_boot_report("v1021-first-vblank","Installed application reached guest execution.");
                v1021_boot_finished=true;
            }
#endif''')
a='''    } catch (const std::exception &e) {
#ifdef PSP_GENERIC_ISO_LAUNCHER
        flush_perf_reports();
#endif
        write_boot_report("boot-error", e.what(), &ge_context);'''
b='''    } catch (const std::bad_alloc &e) {
#ifdef PSP_GENERIC_ISO_LAUNCHER
        // The failing allocation may leave too little memory to construct the
        // ordinary C++ filesystem/status strings. Use a fixed-format report.
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/boot-report.txt","a")){
            std::fprintf(f,"stage=boot-error\\ndetail=bad allocation; installed=%u last_stage=%s\\n",
                unsigned(v1021_installed),v1021_last_stage);
            v1021_memory_row(f,"bad-allocation");std::fclose(f);
        }
#endif
        std::printf("\\nBOOT ERROR: %s\\n",e.what());
        wait_for_exit("Insufficient memory. Send boot-report.txt for diagnosis.");
    } catch (const std::exception &e) {
#ifdef PSP_GENERIC_ISO_LAUNCHER
        flush_perf_reports();
#endif
        write_boot_report("boot-error", e.what(), &ge_context);'''
s=replace(s,a,b)
p.write_text(s)
shutil.copyfile(here/'psp_cia_heap_v1021.hpp',root/'runtime/ben10/psp_cia_heap_v1021.hpp')
# The installed title's exheader stack must match the 1 MiB main stack
# declared by the homebrew executable. Keep other permissions untouched.
p=root/'platform/3ds-ben10/rsf/Ben10-New3DS.rsf';s=p.read_text()
s=replace(s,'  StackSize: 0x40000','  StackSize: 0x100000')
p.write_text(s)
# Validate the new production-only exheader before making the CIA available.
# Older experimental developer-mode test packaging must not be mislabeled
# a V1021 production CIA, so this gate is scoped to the reviewed 124MB RSF.
p=root/'tools/package_ben10_cia.py';s=p.read_text()
s=replace(s,'from pathlib import Path','from pathlib import Path\nfrom validate_cia_launch import verify as verify_cia_launch\nfrom tag_cia_elf import tag_file as tag_cia_elf')
s=replace(s,'        staged=Path(tmp)/"application.cia"','''        staged=Path(tmp)/"application.cia"
        package_elf=args.elf.resolve()
        if args.new3ds_only and args.rsf.name=="Ben10-New3DS.rsf":
            package_elf=Path(tmp)/"cia-only.elf"
            tag_cia_elf(args.elf,package_elf)
''')
s=replace(s,'"-elf",str(args.elf.resolve())','"-elf",str(package_elf.resolve())')
s=replace(s,'        staged.replace(args.output)','''        if args.new3ds_only and args.rsf.name=="Ben10-New3DS.rsf":
            print("V1021 CIA launch metadata:",verify_cia_launch(staged.read_bytes()))
        staged.replace(args.output)''')
p.write_text(s)
shutil.copyfile(here/'validate_cia_launch.py',root/'tools/validate_cia_launch.py')

shutil.copyfile(here/'tag_cia_elf.py',root/'tools/tag_cia_elf.py')
