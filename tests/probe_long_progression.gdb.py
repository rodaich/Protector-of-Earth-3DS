# Observe only host GE submission metadata; do not change guest or renderer state.
import gdb,json,os,struct,subprocess,collections,hashlib
out=open("evidence/frame-submissions.jsonl","w",buffering=1)
def emit(**d):
    line=json.dumps(d,sort_keys=True);out.write(line+"\n");print(line,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("file "+os.environ["ELF"])
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"state":0x0010f2d8}
with open(os.environ["ELF"],"rb") as f:
    for a in hooks.values():
        f.seek(a-0x100000+0x1000)
        if bytes(inf.read_memory(a,4))!=f.read(4):raise gdb.GdbError("binary mismatch")
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
bps["state"].enabled=False
ty=gdb.lookup_type("ben10::PspGeHleTextureView")
def reg(n):return int(gdb.parse_and_eval("$"+n))&0xffffffff
frame=0
rows=[]
modes=collections.Counter()
summaries=[]
keys=set()
def key_action(action,key):
    subprocess.run(["xdotool",action,key],timeout=5,check=True)
    if action=="keydown":keys.add(key)
    else:keys.discard(key)
    emit(stage="key",frame=frame,action=action,key=key)
def summarize():
    signatures=[row[:5] for row in rows]
    textures=[row[5] for row in rows if row[5] is not None]
    record=dict(frame=frame,draws=len(rows),textured=len(textures),
                distinct_textures=len(set(textures)),
                state_signature=hashlib.sha256(repr(signatures).encode()).hexdigest(),
                texture_signature=hashlib.sha256(repr(textures).encode()).hexdigest())
    summaries.append(record)
    emit(stage="frame",**record)
checkpoints={n for start in (30,90,180,270,350) for n in range(start,start+5)}
for seq in range(2400):
    gdb.execute("continue")
    pc=reg("pc")&~1
    if pc==hooks["display"]:
        if frame in checkpoints:summarize()
        frame+=1
        rows=[]
        bps["state"].enabled=frame in checkpoints
        if frame==160:
            wins=subprocess.check_output(["xdotool","search","--onlyvisible","--name","Azahar"],text=True,timeout=5).split()
            if not wins:raise gdb.GdbError("Azahar window missing")
            subprocess.run(["xdotool","windowfocus",wins[0]],timeout=5,check=True)
            key_action("keydown","a")
        if frame==170:key_action("keyup","a")
        if frame==225:key_action("keydown","m")
        if frame==235:key_action("keyup","m")
        if frame==330:key_action("keydown","a")
        if frame==340:key_action("keyup","a")
        if frame==360:break
    elif pc==hooks["state"]:
        regs=struct.unpack("<256I",bytes(inf.read_memory(reg("r2"),1024)))
        texptr=struct.unpack("<I",bytes(inf.read_memory(reg("sp"),4)))[0]
        tex=gdb.Value(texptr).cast(ty.pointer()).dereference()
        tfunc=regs[0xc9]&0x10107
        clear=bool(regs[0xd3]&1)
        valid=bool(int(tex["valid"]))
        if not clear and valid:modes[tfunc]+=1
        rows.append((regs[0x12]&0xffffff,tfunc,clear,
                     regs[0x04]&0xffffff,regs[0xdf]&0xffffff,
                     int(tex["hash"]) if valid else None))
    else:raise gdb.GdbError("unexpected breakpoint")
for key in list(keys):key_action("keyup",key)
for bp in bps.values():bp.delete()
emit(stage="complete",frames=frame,observed=len(summaries),
     unique_state_signatures=len({r["state_signature"] for r in summaries}),
     unique_texture_signatures=len({r["texture_signature"] for r in summaries}),
     texture_modes={hex(k):v for k,v in sorted(modes.items())})
gdb.execute("detach")
out.close()
