# Diagnostic intervention on generic host renderer state only.
# No guest code, game bytes, or save data is modified.
import gdb,json,os,struct,subprocess,time,collections
out=open("evidence/ctrl-probe.jsonl","w",buffering=1)
def emit(**d):
    s=json.dumps(d,sort_keys=True);out.write(s+"\n");print(s,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("file "+os.environ["ELF"])
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"state":0x0010f2d8,"hid":int(gdb.parse_and_eval("(void*)hidKeysHeld"))&~1,"sample":0x00d839bc,"store":0x00dbd3b0}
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
bps["hid"].enabled=False
bps["store"].enabled=False
samples=collections.Counter()
writes_count=collections.Counter()
held=collections.Counter()
variant=os.environ["PROBE_VARIANT"]
keys=set()
def key_action(action,key):
    if variant!="input":return
    subprocess.run(["xdotool",action,key],timeout=5,check=True)
    if action=="keydown":keys.add(key)
    else:keys.discard(key)
    emit(stage="key",frame=frame,action=action,key=key)
frame=normal=patched=0
identity=struct.pack("<16f",1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1)
for seq in range(2400):
    gdb.execute("continue")
    pc=int(gdb.parse_and_eval("$pc"))&~1
    n=names.get(pc)
    if n=="display":
        frame+=1
        if frame==30:bps["state"].enabled=True
        if frame==1:emit(stage="first_frame")
        if frame==49:
            bps["hid"].enabled=True
            if variant=="input":
                wins=subprocess.check_output(["xdotool","search","--onlyvisible","--name","Azahar"],text=True,timeout=5).split()
                if not wins:raise gdb.GdbError("Azahar window missing")
                subprocess.run(["xdotool","windowfocus",wins[0]],timeout=5,check=True)
            key_action("keydown","a")
        if frame==55:key_action("keyup","a")
        if frame==65:key_action("keydown","m")
        if frame==71:key_action("keyup","m")
        if frame==75:bps["hid"].enabled=False
        if frame==76:break
    elif n=="hid":
        lr=int(gdb.parse_and_eval("$lr"))&~1
        tmp=gdb.Breakpoint("*%#x"%lr,temporary=True,internal=True)
        gdb.execute("continue")
        if (int(gdb.parse_and_eval("$pc"))&~1)!=lr:
            raise gdb.GdbError("HID return breakpoint mismatch")
        value=int(gdb.parse_and_eval("$r0"))&0xffffffff
        held[(frame,value)]+=1
    elif n=="sample":
        # Observe the generic SceCtrlData writer and its button-word store.
        # Never inspect or modify game-specific memory or data.
        def reg(k):return int(gdb.parse_and_eval("$"+k))&0xffffffff
        dest,count,lr=reg("r1"),reg("r2"),reg("lr")&~1
        samples[frame]+=1
        if not 1<=count<=64:
            emit(stage="sample_unexpected_count",frame=frame,count=count)
            continue
        tmp=gdb.Breakpoint("*%#x"%lr,temporary=True,internal=True)
        bps["store"].condition="$r1 == %#x"%(dest+4)
        bps["store"].enabled=True
        gdb.execute("continue")
        stop=reg("pc")&~1
        if stop==hooks["store"]:
            # r2 is the value being stored in the first sample's button word.
            writes_count[(frame,reg("r2"))]+=1
            bps["store"].enabled=False
            gdb.execute("continue")
            stop=reg("pc")&~1
        bps["store"].enabled=False
        if stop!=lr:raise gdb.GdbError("sample return breakpoint mismatch")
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
for key in list(keys):key_action("keyup",key)
for bp in bps.values():bp.delete()
for f,n in sorted(samples.items()):
    emit(stage="sample",frame=f,count=n)
for (f,v),n in sorted(writes_count.items()):
    emit(stage="guest_button_store",frame=f,mask=hex(v),count=n)
for (f,v),n in sorted(held.items()):
    emit(stage="hid",frame=f,mask=hex(v),count=n)
emit(stage="complete",variant=variant,frames=frame,normal=normal,patched=patched,
    a_observed=any(v&1 for (_,v) in held),start_observed=any(v&8 for (_,v) in held),sample_calls=sum(samples.values()),button_stores=sum(writes_count.values()),cross_store=any(v&0x4000 for (f,v) in writes_count if 49<=f<55),start_store=any(v&8 for (f,v) in writes_count if 65<=f<71))
gdb.execute("detach")
out.close()
