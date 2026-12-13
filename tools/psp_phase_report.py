"""Quantify only visually marked phases, never equate VBlanks with real FPS."""
import json
import re
import sys
from pathlib import Path

def measure(report, markers):
    samples={}
    for line in Path(report).read_text(errors="replace").splitlines():
        if not line.startswith("detail=vblanks="): continue
        row=dict(re.findall(r"(\w+)=(\d+)",line[7:]))
        if all(k in row for k in ("vblanks","interval_ms","gpu_frames","scanout_frames")):
            samples[int(row["vblanks"])]=dict((k,int(v)) for k,v in row.items())
    observed=[]
    for line in Path(markers).read_text().splitlines():
        f=line.split("\t")
        if len(f)==3 and f[1].isdigit() and f[2] in ("menu","save","battle-candidate","unknown"):
            observed.append((int(f[1]),f[2]))
    sums={k:{"interval_ms":0,"guest_vblanks":0,"presented_frames":0,"intervals":0} for k in ("menu","save","battle-candidate")}
    for (a,phase),(b,next_phase) in zip(observed,observed[1:]):
        # Only adjacent captures in the same phase; don't include transitions.
        if phase!=next_phase or phase not in sums or b<=a:continue
        keys=sorted(k for k in samples if a<=k<=b)
        if not keys or keys[0]!=a or keys[-1]!=b:continue
        for prev,cur in zip(keys,keys[1:]):
            x,y=samples[prev],samples[cur]; dt=y["interval_ms"]
            presented=y["gpu_frames"]+y["scanout_frames"]-x["gpu_frames"]-x["scanout_frames"]
            if dt<=0 or presented<0:continue
            out=sums[phase];out["interval_ms"]+=dt;out["guest_vblanks"]+=cur-prev;out["presented_frames"]+=presented;out["intervals"]+=1
    for phase,out in sums.items():
        if out["interval_ms"]:
            out["guest_vblanks_per_second"]=round(out["guest_vblanks"]*1000/out["interval_ms"],3)
            out["presentations_per_second"]=round(out["presented_frames"]*1000/out["interval_ms"],3)
        out["status"]="measured-candidate-needs-visual-confirmation" if phase=="battle-candidate" and out["intervals"] else "measured" if out["intervals"] else "not-observed"
    return sums
if __name__=="__main__":
    print(json.dumps(measure(sys.argv[1],sys.argv[2]),indent=2))
