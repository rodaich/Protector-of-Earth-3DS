"""Local ISO name and build identity; no guest payload is copied into results."""
import re, struct, subprocess, unicodedata
from datetime import datetime, timezone
from pathlib import Path

def sfo_title(data):
    if len(data)<20 or data[:4]!=b'\0PSF': return None
    _,_,keys,values,count=struct.unpack_from('<4sIIII',data)
    if count>1024 or not 20+16*count<=keys<=values<=len(data): return None
    for i in range(count):
        key,fmt,size,maximum,offset=struct.unpack_from('<HHIII',data,20+16*i)
        k=keys+key
        if k>=values: continue
        end=data.find(b'\0',k,values)
        if end<0 or data[k:end]!=b'TITLE': continue
        v=values+offset
        if fmt!=0x0204 or not 0<size<=maximum or v+size>len(data): return None
        return data[v:v+size].split(b'\0',1)[0].decode('utf-8','replace').strip() or None
    return None

def game_title(iso, sevenzip):
    try:
        with subprocess.Popen([str(sevenzip),'x','-so','-y',str(iso),'PSP_GAME/PARAM.SFO'],
             stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,stdin=subprocess.DEVNULL) as p:
            data=p.stdout.read(65537)
            if len(data)>65536: p.kill()
            if p.wait()==0 and len(data)<=65536:
                title=sfo_title(data)
                if title: return title
    except (OSError, ValueError, struct.error): pass
    return Path(iso).stem

def safe_title(title):
    title=unicodedata.normalize('NFKC',title)
    title=re.sub(r'[<>:"/\\|?*\x00-\x1f]', '-', title)
    title=re.sub(r'\s+',' ',title).strip(' .-')[:70].rstrip(' .')
    return title or 'PSP-game'

def source_revision(root):
    try:
        value=subprocess.check_output(['git','-C',str(root),'rev-parse','HEAD'],stderr=subprocess.DEVNULL,text=True).strip()
        if re.fullmatch(r'[0-9a-f]{40}',value): return value
    except (OSError,subprocess.SubprocessError): pass
    return 'unknown'

def output_name(title, version, variant, commit, stamp=None):
    stamp=stamp or datetime.now(timezone.utc).strftime('%Y%m%d-%H%M%S-%f')
    return f'{safe_title(title)} - {version}-{variant}-{commit[:8]}-{stamp}.3dsx'
