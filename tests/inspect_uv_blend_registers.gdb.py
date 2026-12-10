# Aggregate generic GPU register state only; no guest data or code exported.
import gdb,json,os,struct,math
out=open("evidence/uv-blend-state.jsonl","w",buffering=1)
def emit(**d):
    s=json.dumps(d,sort_keys=True);out.write(s+"\n");print(s,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"state":0x0010f2d8}
with open(os.environ["ELF"],"rb") as f:
    for n,a in hooks.items():
        f.seek(a-0x100000+0x1000)
        if bytes(inf.read_memory(a,4))!=f.read(4):raise gdb.GdbError("binary mismatch")
emit(stage="validated",hooks=len(hooks))
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
names={v:k for k,v in hooks.items()}
bps["state"].enabled=False
frame=0;normal=0;clear=0
for seq in range(180):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc"))&~1
    n=names.get(pc)
    if n=="display":
        frame+=1
        if frame==32:bps["state"].enabled=True
        if frame>=52:break
    elif n=="state":
        ptr=int(gdb.parse_and_eval("$r2"))&0xffffffff
        regs=struct.unpack("<256I",bytes(inf.read_memory(ptr,1024)))
        if regs[0xd3]&1:clear+=1;continue
        normal+=1
        # GeRegisters layout: reg[256], bone[96], world[12], view[12], tgen[12].
        matrix=struct.unpack("<12f",bytes(inf.read_memory(ptr+1504,48)))
        w=regs[0xdf]&0xffffff
        emit(stage="normal",frame=frame,through=bool(regs[0x12]&0x800000),
            map_mode=regs[0xc0]&3,tex_format=regs[0xc3]&15,
            tgen_finite=all(math.isfinite(x) for x in matrix),
            tgen_xy_linear_nonzero=sum(matrix[i]!=0 for i in (0,1,3,4)),
            blend_enabled=bool(regs[0x21]&1),blend_word=hex(w),
            old_blend=[(w>>4)&15,(w>>8)&15,w&15],
            corrected_blend=[w&15,(w>>4)&15,(w>>8)&7],
            alpha_mask=(regs[0xdb]>>16)&255,
            clut_format=regs[0xc5]&3,clut_shift=(regs[0xc5]>>2)&31,
            clut_mask=(regs[0xc5]>>8)&255,clut_start=(regs[0xc5]>>16)&31)
        if normal>=24:bps["state"].enabled=False
    else:break
for bp in bps.values():bp.delete()
emit(stage="complete",frames=frame,normal=normal,clear=clear)
gdb.execute("detach")
out.close()
