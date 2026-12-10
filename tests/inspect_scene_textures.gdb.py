# Read-only aggregate diagnostics, no guest asset bytes saved.
import gdb,json,os,struct,collections
out=open("evidence/texture-state.jsonl","w",buffering=1)
def emit(**d):
    s=json.dumps(d,sort_keys=True);out.write(s+"\n");print(s,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"state":0x0010f2d8,"bind":0x0010e10c}
with open(os.environ["ELF"],"rb") as f:
    for n,a in hooks.items():
        f.seek(a-0x100000+0x1000)
        if bytes(inf.read_memory(a,4))!=f.read(4):raise gdb.GdbError("binary mismatch")
emit(stage="validated",hooks=len(hooks))
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
names={v:k for k,v in hooks.items()}
bps["state"].enabled=False
bps["bind"].enabled=False
counts={k:0 for k in hooks}
for seq in range(350):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc"))&~1
    n=names.get(pc)
    if not n:emit(stage="unexpected",pc=hex(pc));break
    counts[n]+=1
    if n=="display":
        emit(stage="display",count=counts[n])
        if counts[n]==32:
            bps["state"].enabled=True
            bps["bind"].enabled=True
        if counts[n]>=64:break
    elif n=="bind":
        rgba=int(gdb.parse_and_eval("$r1"))&0xffffffff
        w=int(gdb.parse_and_eval("$r2"))&0xffff
        h=int(gdb.parse_and_eval("$r3"))&0xffff
        emit(stage="bind",frame=counts["display"],has_texture=bool(rgba),width=w,height=h)
        if counts[n]>=48:bps[n].enabled=False
    else:
        ptr=int(gdb.parse_and_eval("$r2"))&0xffffffff
        regs=struct.unpack("<256I",bytes(inf.read_memory(ptr,1024)))
        sp=int(gdb.parse_and_eval("$sp"))&0xffffffff
        tex_addr=struct.unpack("<I",bytes(inf.read_memory(sp,4)))[0]
        raw=bytes(inf.read_memory(tex_addr,32))
        rgba,size,w,h=struct.unpack_from("<IIHH",raw)
        valid=bool(raw[24])
        rec=dict(stage="state",index=counts[n],frame=counts["display"],prim=(regs[4]>>16)&7,
            vcount=regs[4]&65535,vtype=hex(regs[0x12]),color_format=(regs[0x12]>>2)&7,
            clear_mode=bool(regs[0xd3]&1),clear_mask=(regs[0xd3]>>8)&7,
            texture_enabled=bool(regs[0x1e]&1),texture_format=regs[0xc3]&15,
            texture_function=regs[0xc9]&7,texture_alpha=bool(regs[0xc9]&256),
            material_rgb=hex(regs[0x55]&0xffffff),material_alpha=regs[0x58]&255,
            alpha_test=bool(regs[0x22]&1),blend=bool(regs[0x21]&1),
            alpha_reference=(regs[0xdb]>>8)&255,alpha_func=regs[0xdb]&7,
            texture_valid=valid,width=w,height=h,texture_size=size)
        if valid and rgba and size==w*h*4 and w*h>0:
            # At most 64 evenly spaced texels; export counts only.
            samples=[bytes(inf.read_memory(rgba+4*(i*(w*h)//min(64,w*h)),4)) for i in range(min(64,w*h))]
            rec.update(sampled_texels=len(samples),rgb_nonblack=sum(any(p[:3]) for p in samples),alpha_nonzero=sum(p[3]>0 for p in samples))
        emit(**rec)
        if counts[n]>=96:bps[n].enabled=False
for bp in bps.values():bp.delete()
emit(stage="complete",counts=counts)
gdb.execute("detach")
out.close()
