# Aggregate import frequencies from the existing binary, without reading assets.
import gdb,json,os,struct,collections,re
out=open("evidence/import-loop.jsonl","w",buffering=1)
def emit(**d):
    s=json.dumps(d,sort_keys=True);out.write(s+"\n");print(s,flush=True)
gdb.execute("set pagination off")
gdb.execute("set confirm off")
gdb.execute("set remotetimeout 20")
gdb.execute("set architecture arm")
gdb.execute("target remote 127.0.0.1:24689")
inf=gdb.selected_inferior()
hooks={"display":0x00d9d7ac,"cached":0x00dcb0ec,"import":0x00dcb9a8}
with open(os.environ["ELF"],"rb") as f:
    for n,a in hooks.items():
        f.seek(a-0x100000+0x1000)
        if bytes(inf.read_memory(a,4))!=f.read(4):raise gdb.GdbError("binary mismatch: "+n)
emit(stage="validated",hooks=len(hooks))
bps={k:gdb.Breakpoint("*%#x"%v,internal=True) for k,v in hooks.items()}
names={v:k for k,v in hooks.items()}
for n in ("cached","import"):bps[n].enabled=False
counts=collections.Counter()
samples=collections.Counter()
window=None;budget=0
def reg(n):return int(gdb.parse_and_eval("$"+n))&0xffffffff
for seq in range(700):
    gdb.execute("continue")
    n=names.get(reg("pc")&~1)
    if not n:emit(stage="unexpected");break
    counts[n]+=1
    if n=="display":
        frame=counts[n]
        if frame in (4,16,32):
            window=frame;budget=150
            for k in ("cached","import"):bps[k].enabled=True
        if frame>=48:break
    else:
        if n=="cached":
            size,ptr=reg("r2"),reg("r3")
            nid=struct.unpack("<I",bytes(inf.read_memory(reg("sp"),4)))[0]
        else:
            size,ptr,nid=reg("r1"),reg("r2"),reg("r3")
        module="invalid"
        if 0<size<=80:
            try:
                s=bytes(inf.read_memory(ptr,size)).decode("ascii")
                if re.fullmatch(r"[A-Za-z0-9_]+",s):module=s
            except (UnicodeError,gdb.MemoryError):pass
        samples[(window,n,module,hex(nid))]+=1
        budget-=1
        if budget<=0:
            for k in ("cached","import"):bps[k].enabled=False
for bp in bps.values():bp.delete()
for (window,hook,module,nid),count in samples.most_common():
    emit(stage="sample",window=window,hook=hook,module=module,nid=nid,count=count)
emit(stage="complete",counts=counts,valid=sum(c for (_,_,m,_),c in samples.items() if m!="invalid"))
gdb.execute("detach")
out.close()
