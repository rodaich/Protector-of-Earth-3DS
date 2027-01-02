#!/usr/bin/env python3
"""Add checked ordinary-RAM LWR native lowering to pinned psprism emitter.
Keep native slow case for every LWR and all unproven/VRAM/observer cases.
"""
import argparse,hashlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('upstream_backend',type=Path);p.add_argument('out',type=Path);a=p.parse_args();s=a.upstream_backend.read_text()
x='  const auto &d = i.d;\n  std::string_view mnemonic;\n  unsigned width;\n  switch (d.op) {'
y='''  const auto &d = i.d;
  // PRISM10: Allegrex little-endian LWR merges low bytes of the aligned
  // word into rt, leaving higher bytes unchanged. Preserve checked slow
  // fallback and all original register contents until RAM range proved.
  // r7 may contain a JR target during a delay slot; use only r1,ip,r8,r10.
  if (d.op == 0x26) {
    const int offset = static_cast<std::int16_t>(d.word);
    const unsigned displacement = offset < 0 ? -offset : offset;
    const auto arithmetic = offset < 0 ? "sub" : "add";
    auto address = read(out, "r1", d.rs);
    for (unsigned part : {displacement & 255U, displacement & 0xff00U}) {
      if (part) { out << arithmetic << " r1," << address << ",#" << part << "\\n"; address = "r1"; }
    }
    out << "bic r1," << address << ",#0xe0000000\\n"
        << "and r8,r1,#3\\nbic r1,r1,#3\\n"
        << "rsb ip,r1,#0x0a000000\\nsub ip,ip,#4\\n"
        << "cmp r2,ip,ror #2\\nbls .Lslow" << fault_pc << "\\n"
        << "ldr r10,[r9,r1]\\nlsl r8,r8,#3\\n"
        << "mvn ip,#0\\nmov ip,ip,lsr r8\\n";
    const auto old = read(out, "r1", d.rt);
    out << "bic r1," << old << ",ip\\norr r1,r1,r10,lsr r8\\n";
    write(out,d.rt,"r1");
    return true;
  }
  std::string_view mnemonic;
  unsigned width;
  switch (d.op) {'''
assert s.count(x)==1;s=s.replace(x,y);a.out.write_text('// SPDX-License-Identifier: GPL-3.0-or-later\n// Adapted from pinned psprism, Copyright (C) 2026 Anthony Hofmeister.\n'+s)
print('patched pinned backend; LWR only; sha256='+hashlib.sha256(a.out.read_bytes()).hexdigest())
