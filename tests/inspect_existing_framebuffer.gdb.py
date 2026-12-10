# Read-only diagnostic: never persist or render guest framebuffer bytes.
import gdb, hashlib, json, os, struct, time
out = open("evidence/framebuffer-metrics.jsonl", "w", buffering=1)
def emit(**values):
    out.write(json.dumps(values, sort_keys=True)+"\n")
    print(json.dumps(values, sort_keys=True), flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf = gdb.selected_inferior()
# ELF addresses from the exact prebuilt binary; guard against relocation/mismatch.
site=0x00d9d7ac
ret=site+4
elf=os.environ["ELF"]
with open(elf,"rb") as f:
    f.seek(site-0x00100000+0x1000)
    expected=f.read(4)
actual=bytes(inf.read_memory(site,4))
emit(stage="site-validation", site=hex(site), match=actual==expected)
if actual!=expected:
    raise gdb.GdbError("ELF address mapping mismatch; do not sample arbitrary memory")
sitebp=gdb.Breakpoint("*%#x"%site, internal=True)
bp=gdb.Breakpoint("*%#x"%ret, internal=True)
bp.enabled=False
for n in range(8):
    gdb.execute("continue")
    if (int(gdb.parse_and_eval("$pc")) & ~1)!=site:
        emit(stage="unexpected-stop", where="call-site");break
    guest=int(gdb.parse_and_eval("$r1")) & 0xffffffff
    span=int(gdb.parse_and_eval("$r2")) & 0xffffffff
    sitebp.enabled=False;bp.enabled=True
    gdb.execute("continue")
    bp.enabled=False;sitebp.enabled=True
    pc=int(gdb.parse_and_eval("$pc")) & ~1
    if pc!=ret:
        emit(stage="unexpected-stop", pc=hex(pc))
        break
    pointer=int(gdb.parse_and_eval("$r0")) & 0xffffffff
    if pointer==0 or span!=512*272*4:
        emit(stage="sample", index=n, mapped=pointer!=0, guest_address=hex(guest), span_bytes=span, skipped=True)
        continue
    # 32 regularly spaced visible rows in the observed 512-stride RGBA8888 format.
    # No frame or guest memory is written to disk. Only aggregate counts/hashes.
    rows=[]
    try:
        for y in range(0,272,8):
            rows.append(bytes(inf.read_memory(pointer+y*512*4,480*4)))
    except gdb.MemoryError as e:
        emit(stage="read-error", index=n, address=hex(pointer), error=str(e))
        break
    data=b"".join(rows)
    rgb={data[i:i+3] for i in range(0,len(data),4)}
    nonblack=sum(data[i]!=0 or data[i+1]!=0 or data[i+2]!=0 for i in range(0,len(data),4))
    emit(stage="sample",index=n, mapped=True, host_pointer=hex(pointer),
        guest_address=hex(guest), span_bytes=span, visible_rows=len(rows), pixels=len(data)//4, nonblack_rgb=nonblack,
        unique_rgb=len(rgb), sha256=hashlib.sha256(data).hexdigest())
bp.delete();sitebp.delete()
emit(stage="complete")
gdb.execute("detach")
out.close()
