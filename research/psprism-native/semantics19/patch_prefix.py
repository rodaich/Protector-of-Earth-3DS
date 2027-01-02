#!/usr/bin/env python3
"""Complete actual-original checked helper prefix fixes from PRISM18 census."""
import argparse,json,pathlib,shutil,struct
p=argparse.ArgumentParser();p.add_argument('prior',type=pathlib.Path);p.add_argument('words',type=pathlib.Path);p.add_argument('out',type=pathlib.Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
w=dict(struct.iter_unpack('<II',a.words.read_bytes()))
groups={n:sum(1 for x in w.values() if cond(x))for n,cond in [('vcrsp',lambda x:x>>26==0x3c and 20<=((x>>21)&31)<=23),('matrix_init',lambda x:x>>26==0x3c and ((x>>21)&31)==28 and ((x>>16)&31)in(3,6,7)),('vrot',lambda x:x>>26==0x3c and ((x>>21)&31)==29)]}
assert groups['vcrsp']==8 and groups['matrix_init']==20 and groups['vrot']==3,groups
for f in ('runtime.cpp','main.cpp','generated_registry.cpp','current.cpp','engine.cpp','wire.hpp','pack_entries.hpp','native.S'):(a.out/f).write_bytes((a.prior/f).read_bytes())
shutil.copytree(a.prior/'include',a.out/'include',dirs_exist_ok=True);shutil.copytree(a.prior/'steps',a.out/'steps',dirs_exist_ok=True)
hp=a.out/'include/prism_backend/vfpu.hpp';s=hp.read_text()
start=s.index('        if ((instruction & 0xffffff80U) == 0xf3838080U) {');end=s.index('        if (group <= 3)',start)
s=s[:start]+'''        if (group == 28 && (((instruction >>16U)&31u)==3u ||
                             ((instruction >>16U)&31u)==6u ||
                             ((instruction >>16U)&31u)==7u)) {
            const unsigned operation=(instruction>>16u)&31u;
            const unsigned side=static_cast<unsigned>(size);
            float matrix[16]{}, previous[16]{};
            vfpu_read_matrix(state,vd,side,previous);
            for(unsigned row=0;row<side;++row)for(unsigned col=0;col<side;++col)
                matrix[row*4+col]=operation==7u?1.0F:(operation==3u&&row==col?1.0F:0.0F);
            const unsigned last=side-1u,dp=state.vfpu_ctrl[2];
            auto rewritten=state.vfpu_ctrl[0]&~0xffu;
            for(unsigned lane=0;lane<4;++lane){
                const bool one=operation==7u||(operation==3u&&lane==last);
                rewritten|=(one?1u:0u)<<(lane*2u);
                rewritten|=1u<<(12u+lane);
            }
            vfpu_apply_prefix(matrix+last*4u,4,rewritten);
            for(unsigned col=0;col<side;++col)if(dp&(1u<<(8u+col)))
                matrix[last*4+col]=previous[last*4+col];
            vfpu_write_matrix(state,vd,side,matrix);vfpu_eat_prefixes(state);
            return;
        }
'''+s[end:]
start=s.index('        if (group >= 20 && group <= 23) {');end=s.index('        if (group == 29) {',start)
s=s[:start]+'''        if (group >= 20 && group <= 23) {
            vfpu_read_vector(state,vs,size,source);
            vfpu_read_vector(state,vt,size,target);
            const std::uint32_t mask=0x000f00ffu;
            if(size==3){
                result[0]=source[1]*target[2]-source[2]*target[1];
                result[1]=source[2]*target[0]-source[0]*target[2];
                vfpu_apply_prefix(target,4,(state.vfpu_ctrl[1]&~mask)|0x000200b1u);
                vfpu_apply_prefix(source,4,state.vfpu_ctrl[0]);
                result[2]=source[0]*target[0]+source[1]*target[1]+source[2]*target[2]+source[3]*target[3];
            }else if(size==4){
                result[0]=source[0]*target[3]+source[1]*target[2]-source[2]*target[1]+source[3]*target[0];
                result[1]=-source[0]*target[2]+source[1]*target[3]+source[2]*target[0]+source[3]*target[1];
                result[2]=source[0]*target[1]-source[1]*target[0]+source[2]*target[3]+source[3]*target[2];
                vfpu_apply_prefix(target,4,(state.vfpu_ctrl[1]&~mask)|0x000700e4u);
                vfpu_apply_prefix(source,4,state.vfpu_ctrl[0]);
                result[3]=source[0]*target[0]+source[1]*target[1]+source[2]*target[2]+source[3]*target[3];
            }else if(size==2){
                vfpu_apply_prefix(target,4,state.vfpu_ctrl[1]&~mask);
                vfpu_apply_prefix(source,4,state.vfpu_ctrl[0]);
                result[1]=source[2]*target[2];
            }
            const auto dp=state.vfpu_ctrl[2];const unsigned last=static_cast<unsigned>(size-1);
            state.vfpu_ctrl[2]=size==1?0u:((dp&(1u<<8))<<last)|((dp&3u)<<(last*2u));
        }
'''+s[end:]
start=s.index('        if (group == 29) {');end=s.index('\n    }\n\n    vfpu_apply_destination_prefix',start)
s=s[:start]+'''        if (group == 29) {
            const auto imm=(instruction>>16u)&31u;
            const unsigned sine_lane=(imm>>2u)&3u,cosine_lane=imm&3u;
            float scalar[4]{};
            vfpu_read_vector(state,vs,1,scalar);
            const float raw=scalar[0];
            vfpu_apply_prefix(scalar,1,state.vfpu_ctrl[0]);
            constexpr float hp=1.57079632679489661923F;
            float sine=std::sin(scalar[0]*hp);
            float cosine=std::cos(raw*hp);
            if(imm&16u)sine=std::bit_cast<float>(std::bit_cast<std::uint32_t>(sine)^0x80000000u);
            if(sine_lane==cosine_lane)for(int i=0;i<size;++i)result[i]=sine;
            else if(sine_lane<static_cast<unsigned>(size))result[sine_lane]=sine;
            if(((vd>>2u)&7u)==((vs>>2u)&7u)){
                const auto src_index=vfpu_index(vs,1,0);
                for(int i=0;i<size;++i)if(vfpu_index(vd,size,i)==src_index){cosine=std::cos(result[i]*hp);break;}
            }
            if(cosine_lane<static_cast<unsigned>(size))result[cosine_lane]=cosine;
            state.vfpu_ctrl[2]&=~((3u<<(cosine_lane*2u))|(1u<<(8u+cosine_lane)));
        }'''+s[end:]
hp.write_text(s)
print(json.dumps({'actual_original_sites':groups,'changed_only_checked_prefix_semantics':True,'native_asm_unchanged':True,'original_gameplay_validated':False},indent=2))
