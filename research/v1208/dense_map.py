"""Emit only exact sparse block offsets for the bounded dense runtime.
The runtime constructs dense resident word-page IDs once per authenticated
load, so the precomputed open-address hash arrays are redundant. Preserve
descriptor order, archive identity, source bounds and block IDs exactly.
No original bytes included in this reusable emitter.
"""
from pathlib import Path
import argparse,json,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1195'))
from hash_maps import parse
def emit(source,dest):
 arrays,descs=parse(source.read_text())
 lines=['#pragma once','#include "psp_script_binding_v1195.hpp"','#include <array>','namespace psp::v1195 {',
 'struct Descriptor{std::array<std::uint8_t,32> identity; psp::v1193::Archive archive;};']
 for i,rows in enumerate(arrays):
  lines.append(f'inline constexpr psp::v1193::Block blocks{i}[]={{'+','.join(f'{{{off}u,{id}u}}'for off,id in rows)+'};')
 lines.append('inline constexpr Descriptor descriptors[]={')
 for key,fi,off,n,i,count in descs:
  # trailing hash pointer/capacity/seed/probe fields default to zero
  lines.append('{{'+key+'},{'+f'{fi}u,{off}u,{n}u,blocks{i},{count}u'+'}},')
 lines+=['};','inline constexpr unsigned descriptor_count=sizeof(descriptors)/sizeof(descriptors[0]);','}']
 dest.write_text('\n'.join(lines)+'\n')
 out_arrays,out_descs=parse(dest.read_text())
 assert arrays==out_arrays and descs==out_descs
 return {'exact_descriptor_order_and_sparse_offsets':True,'archive_maps':len(arrays),'block_offsets':sum(map(len,arrays)),'hash_tables_emitted':0}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('--out',type=Path,required=True);a=p.parse_args();print(json.dumps(emit(a.source,a.out),indent=2))
