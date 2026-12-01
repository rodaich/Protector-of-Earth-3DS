# Allegrex syscall dispatch boundary

The portable `PspMachine` now installs a syscall trampoline on its Allegrex
`Bus`. The trampoline uses a dedicated `syscall_user` context, so it does not
replace the memory bus context. Hosts can register a generic fallback callback with
`set_syscall_handler(handler, user)`, or register exact instruction syscall
codes using `register_syscall(code, handler, user)`. Exact registrations are
checked first; duplicate codes, null handlers, and values outside the 20-bit
instruction field are rejected. `unregister_syscall(code)` removes an exact
registration. The generic callback remains a fallback for codes not present
in the exact registry.

A handled guest SYSCALL returns `true`; the callback is responsible for
updating guest registers and any other architectural state required by the
service. An unhandled syscall remains `Fault::Syscall`, preserving its fault
PC/instruction for diagnostics. The CPU extracts the 20-bit syscall code from
the instruction and advances to the following instruction when handled.

This is intentionally a low-level dispatch hook, not yet a PSP NID resolver.
PSP imported functions are commonly reached through module export/import
stubs and firmware-specific syscall assignments; a NID-to-handler table must
be built from the actual loaded module's import stubs and verified against
Ben 10 call sites. Do not map NIDs directly to the 20-bit syscall code without
parsing the stub and its module context.

Regression coverage in `tests/psp_machine_test.cpp` checks a handled syscall
(callback observes the expected code and writes v0), PC advancement, and the
unhandled-syscall fault path. The callback path does not yet invoke
`ben10::register_psp_hle_modules()`: those handlers currently target the
PSPRecomp `Runtime` and `AllegrexContext` ABI, not this interpreter's
`Cpu`/memory ABI.

Next integration work:
1. The host-side ELF inspector now decodes the base `.lib.stub` records,
   resolves section-contained library/NID/stub pointers, and inventories each
   8-byte function stub. Exact `jr $ra; syscall` instruction pairs expose the
   20-bit code while unknown encodings retain their raw words. The report now
   emits `psp_syscall_bindings`, aligning a recognized function stub with the
   function NID at the same index. Repeated syscall codes are surfaced as
   collisions, never silently resolved; automatic HLE dispatch remains off.
2. Validate that encoding against the actual Ben 10 PRX/ELF and determine how
   the module loader assigns syscall codes to (module, NID) pairs.
3. Add a machine-facing HLE context adapter for guest registers and
   `PspMemory`, starting with verified memory/time/controller calls.
4. Keep unresolved imports explicit and trap with module/NID diagnostics.
5. Validate thread scheduling, callbacks and asynchronous I/O before boot
   claims.

A handled syscall is not evidence that the title has booted. The full module
loader, kernel scheduler, HLE coverage, VFPU, MMIO, GE, audio and game-specific
state remain incomplete.
