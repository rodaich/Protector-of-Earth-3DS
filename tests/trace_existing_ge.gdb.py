# Diagnostic only: instruction addresses in the already-built binary.
# Store counters and scalar register metadata, never code/data/assets from the guest.
import gdb, json, os, time
out=open("evidence/ge-trace.jsonl","w",buffering=1)
def emit(**values):
    line=json.dumps(values,sort_keys=True)
    out.write(line+"\n")
    print(line,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
# Symbol addresses resolved from the ELF distributed with this exact 3DSX.
hooks={
    "display_pointer":0x00d9d7ac,
    "ge_enqueue":0x00da2d94,
    "ge_execute":0x00da13c0,
    "ge_update_stall":0x00da37a4,
    "ge_sync":0x00da390c,
    "ge_log_draw":0x00d9f478,
    "async_draw":0x00d85834,
    "hle_draw":0x00d4d604,
    "software_draw":0x00d89200,
    "hle_transfer":0x00d4d5fc,
    "triangle_sink":0x0010e480,
    "present_batches":0x0010ee2c,
    "texture_bind":0x0010e10c,
    "pica_emit_triangle":0x0010dfa4,
    "pica_flush":0x0010dbf0,
    "pica_end_frame":0x0010dd84,
}
with open(os.environ["ELF"],"rb") as f:
    for name,addr in hooks.items():
        f.seek(addr-0x00100000+0x1000)
        expected=f.read(4)
        actual=bytes(inf.read_memory(addr,4))
        if actual!=expected:
            emit(stage="site-validation",hook=name,address=hex(addr),match=False)
            raise gdb.GdbError("Binary mapping mismatch")
emit(stage="site-validation",match=True,validated_hooks=len(hooks))
bps={name:gdb.Breakpoint("*%#x"%addr,internal=True) for name,addr in hooks.items()}
by_pc={addr:name for name,addr in hooks.items()}
counts={name:0 for name in hooks}
# Keep expensive debugger stops bounded. Counts at the cap are lower bounds.
caps={name:6 for name in hooks}
caps["display_pointer"]=24
caps["present_batches"]=24
t0=time.monotonic()
for seq in range(sum(caps.values())):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc")) & ~1
    name=by_pc.get(pc)
    if name is None:
        emit(stage="unexpected-stop",pc=hex(pc))
        break
    counts[name]+=1
    vals={}
    if name in ("display_pointer","ge_enqueue"):
        vals={"arg1":hex(int(gdb.parse_and_eval("$r1"))&0xffffffff),
              "arg2":hex(int(gdb.parse_and_eval("$r2"))&0xffffffff),
              "arg3":hex(int(gdb.parse_and_eval("$r3"))&0xffffffff)}
    emit(stage="hit",sequence=seq,hook=name,count=counts[name],
        display_calls=counts["display_pointer"],elapsed_ms=int((time.monotonic()-t0)*1000),**vals)
    if counts[name]>=caps[name]:
        bps[name].enabled=False
    if counts["display_pointer"]>=caps["display_pointer"]:
        break
for bp in bps.values(): bp.delete()
emit(stage="complete",counts=counts,capped=[k for k in counts if counts[k]>=caps[k]])
gdb.execute("detach")
out.close()
