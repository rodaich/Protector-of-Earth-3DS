# Bounded, read-only renderer progression test on existing executable.
import gdb,json,os,struct
out=open("evidence/progression.jsonl","w",buffering=1)
def emit(**d):
    s=json.dumps(d,sort_keys=True);out.write(s+"\n");print(s,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"state":0x0010f2d8,"stop":0x00dc443c}
with open(os.environ["ELF"],"rb") as f:
    for n,a in hooks.items():
        f.seek(a-0x100000+0x1000)
        if bytes(inf.read_memory(a,4))!=f.read(4):raise gdb.GdbError("binary mismatch: "+n)
emit(stage="validated",hooks=len(hooks))
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
names={v:k for k,v in hooks.items()}
bps["state"].enabled=False
frame=0;budget=0;clear=0;scene=0
for seq in range(800):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc"))&~1
    k=names.get(pc)
    if k=="display":
        frame+=1
        if frame%16==0:
            emit(stage="frame",frame=frame,clear=clear,scene=scene)
            budget=12
            bps["state"].enabled=True
        if frame>=160:break
    elif k=="state":
        ptr=int(gdb.parse_and_eval("$r2"))&0xffffffff
        regs=struct.unpack("<256I",bytes(inf.read_memory(ptr,1024)))
        if regs[0xd3]&1:clear+=1
        else:
            scene+=1
            emit(stage="scene",frame=frame,prim=(regs[4]>>16)&7,vertices=regs[4]&65535,texture=bool(regs[0x1e]&1))
        budget-=1
        if budget<=0:bps["state"].enabled=False
    elif k=="stop":
        emit(stage="runtime-stop",frame=frame)
        break
    else:
        emit(stage="unexpected",frame=frame);break
for bp in bps.values():bp.delete()
emit(stage="complete",frames=frame,clear=clear,scene=scene)
gdb.execute("detach")
out.close()
