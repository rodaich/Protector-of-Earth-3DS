# B10P runtime handoff package

The host-side PRX loader and the portable Allegrex machine now share a bounded binary handoff format.

## Build the package on the PC

After producing a relocated image with `tools/psp_prx_loader.py`, run:

```powershell
python -m tools.pack_psp_runtime .\ben10-relocated-image\relocated-load-image-report.json --out .\ben10-runtime.b10p
```

The packer verifies the report schema, complete relocation counts, mapped relocated GP, segment sizes and SHA-256 values. It rejects a report with unresolved GP or incomplete relocations. The report's load base is still provisional; packaging does not validate the address against the real PSP loader.

## B10P v1 layout

All integers are little-endian.

- Header (20 bytes): magic `B10P`, version u16 (=1), segment count u16 (1–32), relocated entry u32, relocated GP u32, descriptor-table offset u32.
- Descriptor (20 bytes each): guest address u32, file bytes u32, memory bytes u32, ELF PT_LOAD flags u32, payload offset u32.
- Payloads contain the relocated file-backed bytes only. The runtime zero-fills the remaining PT_LOAD memory range (BSS).

The 3DS-side runtime supplies the stack pointer; the package never embeds a guessed PSP stack address.

## Runtime handoff

`PspMachine::load_module_package(data, size, stack_pointer)` validates the magic/version, descriptor table bounds, payload bounds and overlap, then calls the existing batch PT_LOAD loader. The batch loader validates guest address ranges, executable entry, GP and SP before writing guest memory.

## Scope and safety

B10P is a relocated guest-memory package. It is not a PSP executable, ELF-to-ARM converter, emulator, CIA or proof of gameplay. Imports must still be discovered from the title's actual stubs and explicitly bound to validated library+NID HLE handlers. The load base, PSP module start contract, stack layout, import linking and runtime execution still require title-specific validation.
