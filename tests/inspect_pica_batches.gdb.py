# Trace the existing binary. Export only aggregate numeric metrics, not vertices or textures.
import gdb, json, os, struct, math
out=open("evidence/pica-metrics.jsonl","w",buffering=1)
def emit(**d):
    line=json.dumps(d,sort_keys=True);out.write(line+"\n");print(line,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"flush":0x0010dbf0,"end_frame":0x0010dd84,
       "draw_arrays":0x00da827c,"frame_end":0x00da9014}
with open(os.environ["ELF"],"rb") as f:
    for name,addr in hooks.items():
        f.seek(addr-0x100000+0x1000)
        if bytes(inf.read_memory(addr,4))!=f.read(4):
            emit(stage="site-validation",match=False,hook=name)
            raise gdb.GdbError("Binary mismatch")
emit(stage="site-validation",match=True,hooks=len(hooks))
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
by_pc={v:k for k,v in hooks.items()}
counts={k:0 for k in hooks}
# Offsets verified against DWARF from the exact ARM11 ELF (3440-byte renderer).
def renderer(addr):
    raw=bytes(inf.read_memory(addr,3440))
    u32=lambda off:struct.unpack_from("<I",raw,off)[0]
    u64=lambda off:struct.unpack_from("<Q",raw,off)[0]
    return dict(vbo=u32(24),capacity=u32(3104),count=u32(3108),
        cursor=u32(3312),initialized=u32(3228),frame_has_draws=u32(3264),
        frames=u64(3304),draw_calls=u64(3328),submitted=u64(3336),
        invalid_batches=u64(3344),overflow=u64(3320),converted=u64(3352))
def summarize(r):
    n=r["count"]
    if not r["initialized"] or not r["vbo"] or n%3 or r["cursor"]+n>r["capacity"]:
        return {"valid_batch":False}
    n=min(n,600)
    data=bytes(inf.read_memory(r["vbo"]+r["cursor"]*36,n*36))
    verts=list(struct.iter_unpack("<9f",data))
    finite=sum(all(math.isfinite(c) for c in v) for v in verts)
    nonblack=sum(all(math.isfinite(c) for c in v[3:6]) and any(c>0.01 for c in v[3:6]) for v in verts)
    visible_alpha=sum(math.isfinite(v[6]) and v[6]>0.01 for v in verts)
    valid_depth=sum(math.isfinite(v[2]) and -1<=v[2]<=0 for v in verts)
    nondeg=overlap=0
    for i in range(0,n,3):
        a,b,c=verts[i:i+3]
        if not all(math.isfinite(x) for v in (a,b,c) for x in v[:3]):continue
        area=abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))
        nondeg+=area>1e-8
        overlap+=area>1e-8 and min(v[0] for v in (a,b,c))<1 and max(v[0] for v in (a,b,c))>-1 and min(v[1] for v in (a,b,c))<1 and max(v[1] for v in (a,b,c))>-1
    return dict(valid_batch=True,sampled_vertices=n,finite_vertices=finite,nonblack_vertices=nonblack,
        vertices_with_alpha=visible_alpha,depth_in_range=valid_depth,sampled_triangles=n//3,
        nondegenerate_triangles=nondeg,viewport_bbox_overlap=overlap)
batches=0
last_renderer=None
for seq in range(450):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc"))&~1
    name=by_pc.get(pc)
    if name is None:
        emit(stage="unexpected-stop",pc=hex(pc));break
    counts[name]+=1
    display=counts["display"]
    if name=="display":
        emit(stage="display",count=display)
        if display>=24:break
    elif name in ("flush","end_frame"):
        addr=int(gdb.parse_and_eval("$r0"))&0xffffffff
        r=renderer(addr);last_renderer=addr
        if name=="end_frame":
            emit(stage="end-frame",seq=seq,display_calls=display,**r)
            if counts[name]>=36:bps[name].enabled=False
        elif r["count"]:
            batches+=1
            emit(stage="batch",seq=seq,display_calls=display,batch=batches,**r,**summarize(r))
            if batches>=30:bps[name].enabled=False
        if counts["flush"]>=140:bps["flush"].enabled=False
    elif name=="draw_arrays":
        emit(stage="draw-arrays",seq=seq,display_calls=display,vertices=int(gdb.parse_and_eval("$r2"))&0xffffffff)
        if counts[name]>=30:bps[name].enabled=False
    elif name=="frame_end":
        emit(stage="frame-end",seq=seq,display_calls=display)
        if counts[name]>=36:bps[name].enabled=False
for bp in bps.values():bp.delete()
if last_renderer:
    emit(stage="final-renderer",**renderer(last_renderer))
emit(stage="complete",counts=counts,batches=batches)
gdb.execute("detach")
out.close()
