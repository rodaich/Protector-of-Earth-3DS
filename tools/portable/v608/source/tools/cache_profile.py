"""Select optional certified local audio cache without changing the default."""
import json
from pathlib import Path
MIB=1024*1024
def profile(base,expanded=None,budget_mib=0,free_bytes=None):
    if budget_mib not in (0,128,256,2048):raise ValueError("invalid expansion budget")
    def validate(c):
        if c.get('schema')!=1 or c.get('full_tracks_only') is not True or c.get('decoder')!='ffmpeg-7.1.2-scalar-atrac3p':
            raise ValueError("unsupported audio certificate")
    validate(base)
    # Default has exactly the same tracks and order as V581.
    if not budget_mib or expanded is None:return base
    validate(expanded)
    keys={t['key']:t for t in base['tracks']}
    if len(keys)!=len(base['tracks']):raise ValueError("duplicate base key")
    for t in expanded['tracks']:
        if t['key'] in keys:
            if any(keys[t['key']][k]!=t[k] for k in ('key','frames','bytes','source_sha256','cache_sha256')):
                raise ValueError("conflicting exact certificate")
    base_total=sum(t['bytes'] for t in base['tracks'])
    budget=budget_mib*MIB
    # SD staging can require another full copy. Keep a conservative reserve.
    if free_bytes is not None:budget=min(budget,max(0,(free_bytes-64*MIB)//2))
    if budget<base_total:return base
    rows=list(base['tracks']);total=base_total
    for t in expanded['tracks']:
        if t['key'] in keys:continue
        if t['bytes']<=0:raise ValueError("invalid cache size")
        if total+t['bytes']>budget:continue
        keys[t['key']]=t;rows.append(t);total+=t['bytes']
    return {**base,'tracks':rows,'selected_bytes':total,'budget_bytes':budget}
