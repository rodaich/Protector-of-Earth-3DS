# Diagnostic intervention on generic host renderer state only.
# No guest code, game bytes, or save data is modified.
import gdb,json,os,struct,subprocess,time
out=open("evidence/generic-state-probe.jsonl","w",buffering=1)
def emit(**d):
    s=json.dumps(d,sort_keys=True);out.write(s+"\n");print(s,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("file "+os.environ["ELF"])
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"state":0x0010f2d8}
with open(os.environ["ELF"],"rb") as f:
    for n,a in hooks.items():
        f.seek(a-0x100000+0x1000)
        if bytes(inf.read_memory(a,4))!=f.read(4):raise gdb.GdbError("binary mismatch")
state_type=gdb.lookup_type("PoeGeState")
def field(s,name):
    v=s[name]
    return int(v.address),v.type.sizeof,int(v)
emit(stage="validated",hooks=len(hooks),state_size=state_type.sizeof)
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
names={v:k for k,v in hooks.items()}
bps["state"].enabled=False
frame=normal=patched=0
identity=struct.pack("<16f",1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1)
for seq in range(350):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc"))&~1
    n=names.get(pc)
    if n=="display":
        frame+=1
        if frame==30:bps["state"].enabled=True
        if frame==52:
            # GPU's most recent completed frame remains on screen while CPU paused.
            time.sleep(1)
            subprocess.run(["import","-window","root","evidence/patched-screen.png"],timeout=10,check=True)
            break
    elif n=="state":
        regs_ptr=int(gdb.parse_and_eval("$r2"))&0xffffffff
        regs=struct.unpack("<256I",bytes(inf.read_memory(regs_ptr,1024)))
        if regs[0xd3]&1:continue
        if not (regs[0x12]&0x800000):continue
        normal+=1
        ptr=int(gdb.parse_and_eval("$r3"))&0xffffffff
        s=gdb.Value(ptr).cast(state_type.pointer()).dereference()
        if int(s["vertex_type"])!=(regs[0x12]&0xffffff):
            raise gdb.GdbError("decoded state mismatch")
        matrix=s["matrices"]["texgen"]["m"]
        if matrix.type.sizeof!=64:raise gdb.GdbError("unexpected texture matrix layout")
        w=regs[0xdf]&0xffffff
        fields=[("blend_source_factor",(w>>4)&15,w&15),
                ("blend_destination_factor",(w>>8)&15,(w>>4)&15),
                ("blend_equation",w&15,(w>>8)&7)]
        writes=[]
        for name,old,new in fields:
            addr,size,current=field(s,name)
            if size!=1 or current!=old:raise gdb.GdbError("unexpected blend state: "+name)
            writes.append((addr,bytes([new])))
        # Through-mode UV bypass is equivalent to identity for the old backend.
        inf.write_memory(int(matrix.address),identity)
        for addr,data in writes:inf.write_memory(addr,data)
        patched+=1
        if patched in (1,10,30,60):
            emit(stage="patched",frame=frame,count=patched)
    else:break
for bp in bps.values():bp.delete()
emit(stage="complete",frames=frame,normal=normal,patched=patched)
gdb.execute("detach")
out.close()
