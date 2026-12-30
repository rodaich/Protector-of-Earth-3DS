from pathlib import Path
import argparse
def patch(path):
 p=Path(path);s=p.read_text();n='option(PSP_V946_ATLAS_WATCH "Narrow atlas shadow page proof" OFF)'
 if s.count(n)!=1:raise ValueError('Watch option context changed')
 s=s.replace(n,n+'\noption(PSP_V1157_SOURCE_WATCH "Audit source-backed FI page proof, never skip comparison" OFF)')
 n='if(NOT PSP_V943_ATLAS_EXTERNAL OR PSP_V944_ATLAS_PARALLEL OR PSP_V40_MEMORY_EPOCH)'
 if s.count(n)!=1:raise ValueError('Watch gate context changed')
 s=s.replace(n,'if((NOT PSP_V943_ATLAS_EXTERNAL AND NOT PSP_V1157_SOURCE_WATCH) OR PSP_V944_ATLAS_PARALLEL OR PSP_V40_MEMORY_EPOCH)')
 n='target_compile_definitions(${t} PRIVATE PSP_V946_ATLAS_WATCH=1)'
 if s.count(n)!=1:raise ValueError('Watch compile context changed')
 s=s.replace(n,n+'\n        if(PSP_V1157_SOURCE_WATCH)\n          target_compile_definitions(${t} PRIVATE PSP_V1157_SOURCE_WATCH=1)\n        endif()')
 p.write_text(s)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('cmake_file',type=Path);a=p.parse_args();patch(a.cmake_file)
