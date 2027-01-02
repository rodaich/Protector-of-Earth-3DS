#!/usr/bin/env python3
"""Separate experimental full direct backend. Do not mutate baseline source."""
import argparse,hashlib,re,json
from pathlib import Path
def once(s,a,b):
 assert s.count(a)==1,a
 return s.replace(a,b,1)
def patch_runtime(s):
 # No generated units in this isolated candidate. Existing imported and
 # host trampoline registrations take precedence over direct code fallback.
 s='#include "prism02_current.hpp"\n'+s
 a='void Runtime::register_function(std::uint32_t address, RecompiledFunction function, std::string name) {'
 s=once(s,a,a+'\n    if(functions_.empty())function_presence_.fill(0xffffffffu); // direct original PC map is validated in lookup\n')
 a='if (index < direct_functions_.size()) return direct_functions_[index];'
 s=once(s,a,'if (index < direct_functions_.size() && direct_functions_[index]) return direct_functions_[index];')
 a='return found != functions_.end() ? found->second.function : nullptr;'
 s=once(s,a,'if(found!=functions_.end())return found->second.function;\n    return prism02::contains(c)?&prism02::dispatch:nullptr;')
 return s
def patch_registry(s):
 # Original generated patches are no-op (actual current source proof).
 assert re.search(r'void apply_generated_patches\(GuestMemory &memory\) \{\s*\(void\)memory;\s*\}',s)
 s,k=re.subn(r'^    register_generated_unit_\d+\(runtime\);\n','',s,flags=re.M)
 assert k==58 and len(re.findall(r'^    runtime.register_function\(0x',s,re.M))==195
 return s
def patch_main(s):
 s='#include "prism02_current.hpp"\n'+s
 a='        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);'
 s=once(s,a,a+'\n        write_boot_report("prism02-direct-engine",prism02::report().c_str());\n')
 # Separate native direct binary deliberately does not execute any
 # non-native fallback. Registered thread return and import stubs preserved.
 a='        p3p3ds::install_interpreter_fallback(&interpreter);'
 s=once(s,a,'        p3p3ds::install_interpreter_fallback(nullptr); // direct backend only\n')
 return s
def patch_assembly(s):
 s,k=re.subn(r'^(\.word \d+),refract_\w+$',r'\1,0',s,flags=re.M)
 assert k==195
 a='psprism_start:\nldr r2,[pc]\nb refract_start\n'
 m=re.search(re.escape(a)+r'\.word \d+\n',s);assert m
 s=s[:m.start()]+'psprism_start:\nmvn r0,#0\nbx lr\n'+s[m.end():]
 assert 'refract_' not in s
 return s
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('runtime',type=Path);p.add_argument('registry',type=Path);p.add_argument('main',type=Path);p.add_argument('assembly',type=Path);p.add_argument('out',type=Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
 for src,name,func in [(a.runtime,'runtime.cpp',patch_runtime),(a.registry,'generated_registry.cpp',patch_registry),(a.main,'main.cpp',patch_main),(a.assembly,'native.S',patch_assembly)]:
  t=func(src.read_text());(a.out/name).write_text(t)
 print(json.dumps({'import_wrappers_preserved':195,'generated_units_removed':58,'runtime_lookup_direct_original_pc':True,'existing_interpreter_fallback_disabled':True,'refract_import_symbols_removed':True,'not_runtime_validated':True},indent=2))
