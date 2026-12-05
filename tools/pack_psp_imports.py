#!/usr/bin/env python3
"""Gera o manifesto de imports (B10I 1) consumido por PspMachineHleBridge.

Cada linha associa o endereço relocado de um stub de função importada à
biblioteca e ao NID. O bridge reescreve o stub como `jr $ra; syscall <code>`
e despacha a chamada para o registro HLE do PSPRecomp/P3P3DS.

Uso:
    python3 -m tools.pack_psp_imports EBOOT.BIN -o imports.b10i --load-base 0x08804000
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

from tools.psp_prx_inspect import inspect_elf

ET_EXEC = 0x2
STUB_SIZE = 8


def build_manifest(data: bytes, load_base: int) -> tuple[str, list[str]]:
    report = inspect_elf(data)
    if not report.get("supported"):
        raise ValueError(report.get("reason", "ELF não suportado"))
    # Executáveis estáticos já trazem endereços absolutos; PRX são relativos à base.
    elf_type = struct.unpack_from("<H", data, 16)[0]
    base = 0 if elf_type == ET_EXEC else load_base

    lines = ["B10I 1", "# stub_address library nid"]
    warnings: list[str] = []
    seen: dict[int, str] = {}
    for library in report.get("psp_imports", []):
        name = library.get("library_name")
        if not name or any(ch.isspace() for ch in name):
            warnings.append(f"biblioteca sem nome válido em {library.get('record_offset')}")
            continue
        if not library.get("pointers_resolved", {}).get("nid_table"):
            warnings.append(f"{name}: tabela de NIDs não resolvida")
            continue
        stub_table = int(library["stub_table_pointer"], 16)
        functions = [n for n in library.get("nids", []) if n["kind"] == "function"]
        for index, entry in enumerate(functions):
            address = (base + stub_table + index * STUB_SIZE) & 0xFFFFFFFF
            if address & 3:
                warnings.append(f"{name}: stub {index} desalinhado em 0x{address:08X}")
                continue
            nid = int(entry["nid"], 16)
            label = f"{name}:0x{nid:08X}"
            if address in seen:
                warnings.append(f"stub 0x{address:08X} duplicado ({seen[address]} e {label})")
                continue
            seen[address] = label
            lines.append(f"0x{address:08X} {name} 0x{nid:08X}")
    return "\n".join(lines) + "\n", warnings


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("input", type=Path, help="EBOOT.BIN/PRX ELF descriptografado")
    parser.add_argument("-o", "--output", type=Path, required=True)
    parser.add_argument("--load-base", default="0x08804000",
                        help="base de carga usada em psp_prx_loader (padrão 0x08804000)")
    parser.add_argument("--strict", action="store_true", help="falha se houver avisos")
    args = parser.parse_args(argv)

    manifest, warnings = build_manifest(args.input.read_bytes(), int(args.load_base, 0))
    for warning in warnings:
        print(f"aviso: {warning}", file=sys.stderr)
    if warnings and args.strict:
        return 1
    args.output.write_text(manifest, encoding="ascii")
    count = sum(1 for line in manifest.splitlines() if line.startswith("0x"))
    print(f"{count} stubs escritos em {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
