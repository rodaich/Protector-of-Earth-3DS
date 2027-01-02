#!/usr/bin/env python3
"""Correct checked geometry VFPU operations against exact current reference.
All original instruction bodies remain owner-local, no external game data.
"""
import argparse,json,pathlib,re,shutil,struct,collections
p=argparse.ArgumentParser();p.add_argument('prior',type=pathlib.Path);p.add_argument('words',type=pathlib.Path);p.add_argument('out',type=pathlib.Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
w=dict(struct.iter_unpack('<II',a.words.read_bytes()))
trans=sorted((pc,x)for pc,x in w.items()if x>>26==0x3c and 4<=((x>>21)&31)<=15)
sqrt=sorted((pc,x)for pc,x in w.items()if x>>26==0x34 and ((x>>21)&31)==0 and ((x>>16)&31)==22)
vocp=[(pc,x)for pc,x in w.items()if x>>26==0x34 and ((x>>21)&31)==2 and ((x>>16)&31)==4]
scl=[(pc,x)for pc,x in w.items()if x>>26==0x19 and ((x>>23)&7)==2]
assert len(trans)==54 and len(sqrt)==11 and len(vocp)==10 and len(scl)==44
def one(s,x,y):assert s.count(x)==1,x;return s.replace(x,y)
for f in ('runtime.cpp','main.cpp','generated_registry.cpp','current.cpp','engine.cpp','wire.hpp','pack_entries.hpp'):(a.out/f).write_bytes((a.prior/f).read_bytes())
shutil.copytree(a.prior/'include',a.out/'include',dirs_exist_ok=True);shutil.copytree(a.prior/'steps',a.out/'steps',dirs_exist_ok=True)
hp=a.out/'include/prism_backend/vfpu.hpp';s=hp.read_text()
old='''            float scalar[4]{};
            vfpu_read_vector(state, vt, 1, scalar);
            vfpu_apply_prefix(scalar, 1, state.vfpu_ctrl[1]);
            for (int i = 0; i < size; ++i) {
                result[i] = source[i] * scalar[0];
            }'''
new='''            // VSCL hardware broadcasts scalar from lane0 then applies every
            // output lane's abs/constant/negate target prefix independently.
            float scalar[4]{};
            vfpu_read_vector(state, vt, 1, scalar);
            vfpu_apply_prefix(scalar, size, state.vfpu_ctrl[1] & ~0xffu);
            for (int i = 0; i < size; ++i) {
                result[i] = source[i] * scalar[i];
            }'''
s=one(s,old,new)
start=s.index('        if ((instruction & 0xff808080U) == 0xf1008000U) {');end=s.index('        if (group >= 20 && group <= 23)',start)
s=s[:start]+'''        if (group >= 4 && group <= 15) {
            const int side = static_cast<int>(((instruction >> 23U) & 3u) + 1u);
            const int input_length = size;
            float matrix[16]{}, raw[4]{}, vector[4]{}, transformed[4]{};
            vfpu_read_matrix(state, vs, side, matrix);
            vfpu_read_vector(state, vt, side, raw);
            for (int i=0;i<4;++i) vector[i] = i<input_length ? raw[i] : 0.0F;
            if (side-1>=input_length) vector[side-1]=1.0F;
            for(int row=0;row+1<side;++row){
                float sum=0.0F;
                for(int col=0;col<side;++col)sum+=matrix[row*4+col]*vector[col];
                transformed[row]=sum;
            }
            float final_row[4]{matrix[(side-1)*4],matrix[(side-1)*4+1],
                matrix[(side-1)*4+2],matrix[(side-1)*4+3]};
            vfpu_apply_prefix(final_row,4,state.vfpu_ctrl[0]);
            vfpu_apply_prefix(vector,4,state.vfpu_ctrl[1]);
            for(int col=0;col<4;++col)transformed[side-1]+=final_row[col]*vector[col];
            const auto dp=state.vfpu_ctrl[2];const unsigned last=static_cast<unsigned>(side-1);
            state.vfpu_ctrl[2]=((dp&(1u<<8))<<last)|((dp&3u)<<(last*2u));
            vfpu_apply_destination_prefix(state,transformed,side);
            vfpu_write_vector(state,vd,side,transformed);
            vfpu_eat_prefixes(state);
            return;
        }
'''+s[end:]
needle='        } else if (group == 2 && type == 5) {'
s=one(s,needle,'''        } else if (group == 2 && type == 4) {
            const auto sp=state.vfpu_ctrl[0],tp=state.vfpu_ctrl[1];
            vfpu_read_vector(state,vs,size,source);
            vfpu_apply_prefix(source,size,sp|0x000f0000u);
            float forced[4]{};
            vfpu_apply_prefix(forced,size,(tp&~0xffu)|0x0000f055u);
            for(int i=0;i<size;++i){
                result[i]=std::isnan(source[i])?std::fabs(source[i]):forced[i]+source[i];
                const auto sl=(sp>>(i*2))&3u,tl=(tp>>(i*2))&3u;
                if((sl>=static_cast<unsigned>(size)&&!(sp&(1u<<(12+i))))||
                   (tl>=static_cast<unsigned>(size)&&!(tp&(1u<<(12+i)))))result[i]=0.0F;
            }
'''+needle)
s=one(s,'else if (type == 22) result[i] = std::sqrt(source[i]);','else if (type == 22) result[i] = std::fabs(std::sqrt(source[i]));')
hp.write_text(s)
s=(a.prior/'native.S').read_text();c=collections.Counter()
for pc,x in trans:
 label=f'.Lpc{pc}:\n';assert s.count(label)==1
 m=re.search(r'^'+re.escape(label)+r'(.*?)(?=^\.Lpc\d+:|\Z)',s,re.M|re.S);assert m
 b=m[1]
 # Full-length native VTFM remains guarded identity only; route homogeneous
 # sites to checked exact helper. If no native fast path, original helper entry
 # already used. This preserves known finite identity fast path.
 side=((x>>23)&3)+1;length=1+((x>>7)&1)+((x>>14)&2)
 if side!=length:
  if f'.Lslow{pc}' in b and 'vmla.f32' in b:
   s=s[:m.start(1)]+f'b .Lslow{pc}\n'+b+s[m.end(1):];c['homogeneous_native_routed']+=1
  else:c['homogeneous_existing_helper']+=1
 else:c['full_length_native_or_existing']+=1
for pc,x in sqrt:
 m=re.search(r'^\.Lpc'+str(pc)+r':\n(.*?)(?=^\.Lpc\d+:|\Z)',s,re.M|re.S);assert m
 b=m[1];new,n=re.subn(r'(?m)^vsqrt\.f32 (s\d+),(s\d+)$',lambda z:z[0]+f'\nvabs.f32 {z[1]},{z[1]}',b);s=s[:m.start(1)]+new+s[m.end(1):];c['native_sqrt_lanes']+=n
(a.out/'native.S').write_text(s)
print(json.dumps({'actual_instruction_sites':{'vtfm':len(trans),'vscl':len(scl),'vocp':len(vocp),'vsqrt':len(sqrt)},'native_paths':dict(c),'source_semantics_corrected':True,'gameplay_validated':False},indent=2))
