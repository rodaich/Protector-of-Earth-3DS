#include "poe_ge_matrix.h"
#include "poe_ge_float.h"
#include <string.h>
void poe_ge_matrix_reset(PoeGeMatrixState *s){
 if(!s) return;
 memset(s,0,sizeof(*s));
 poe_gum_identity(&s->world);poe_gum_identity(&s->view);
 poe_gum_identity(&s->proj);poe_gum_identity(&s->texgen);
 for(uint32_t i=0;i<POE_GE_BONE_COUNT;i++)poe_gum_identity(&s->bones[i]);
}
static void put43(PoeGumMatrix*m,uint32_t word,float v){
 uint32_t col=word/3u,row=word%3u;
 m->m[col*4u+row]=v;m->m[col*4u+3u]=(col==3u)?1.0f:0.0f;
}
static void load43(PoeGumMatrix*m,uint32_t*idx,uint32_t p,uint32_t*overflow){
 if(*idx>=12u){(*overflow)++;return;}
 put43(m,(*idx)++,poe_ge_float24_to_float(p));
}
int poe_ge_matrix_command(PoeGeMatrixState*s,uint32_t cmd,uint32_t p){
 if(!s)return 0;
 switch(cmd){
 case POE_GE_CMD_WORLDMATRIXNUMBER:s->world_idx=p&15u;return 1;
 case POE_GE_CMD_VIEWMATRIXNUMBER:s->view_idx=p&15u;return 1;
 case POE_GE_CMD_PROJMATRIXNUMBER:s->proj_idx=p&15u;return 1;
 case POE_GE_CMD_TGENMATRIXNUMBER:s->texgen_idx=p&15u;return 1;
 case POE_GE_CMD_BONEMATRIXNUMBER:s->bone_idx=p&127u;return 1;
 case POE_GE_CMD_WORLDMATRIXDATA:load43(&s->world,&s->world_idx,p,&s->overflow_words);s->dirty|=POE_GE_DIRTY_WORLD;return 1;
 case POE_GE_CMD_VIEWMATRIXDATA:load43(&s->view,&s->view_idx,p,&s->overflow_words);s->dirty|=POE_GE_DIRTY_VIEW;return 1;
 case POE_GE_CMD_TGENMATRIXDATA:load43(&s->texgen,&s->texgen_idx,p,&s->overflow_words);s->dirty|=POE_GE_DIRTY_TGEN;return 1;
 case POE_GE_CMD_PROJMATRIXDATA:
  if(s->proj_idx>=16u)s->overflow_words++;
  else s->proj.m[s->proj_idx++]=poe_ge_float24_to_float(p);
  s->dirty|=POE_GE_DIRTY_PROJ;return 1;
 case POE_GE_CMD_BONEMATRIXDATA:
  if(s->bone_idx>=POE_GE_BONE_TOTAL_WORDS)s->overflow_words++;
  else{uint32_t b=s->bone_idx/12u,w=s->bone_idx%12u;put43(&s->bones[b],w,poe_ge_float24_to_float(p));s->bone_idx++;}
  s->dirty|=POE_GE_DIRTY_BONES;return 1;
 default:return 0;
 }
}
void poe_ge_matrix_mvp(const PoeGeMatrixState*s,PoeGumMatrix*out){
 PoeGumMatrix vw;if(!s||!out)return;
 poe_gum_multiply(&vw,&s->view,&s->world);poe_gum_multiply(out,&s->proj,&vw);
}
uint32_t poe_ge_matrix_take_dirty(PoeGeMatrixState*s){
 if(!s) return 0;
 uint32_t d=s->dirty;
 s->dirty=0;
 return d;
}
