#include "poe_anim.h"
#include <math.h>
#include <string.h>

static int finite_trs(const PoeAnimTRS *v) {
    if (!v) return 0;
    for (int i=0;i<3;i++)
        if (!isfinite(v->translation[i]) || !isfinite(v->scale[i])) return 0;
    for (int i=0;i<4;i++) if (!isfinite(v->rotation[i])) return 0;
    float q=0.0f;
    for (int i=0;i<4;i++) q+=v->rotation[i]*v->rotation[i];
    return q>1.0e-12f;
}
void poe_anim_identity(float out[16]) {
    if (!out) return;
    memset(out,0,16*sizeof(float));
    out[0]=out[5]=out[10]=out[15]=1.0f;
}
static void multiply(float out[16],const float a[16],const float b[16]) {
    float t[16];
    for(int c=0;c<4;c++) for(int r=0;r<4;r++) {
        float v=0.0f;
        for(int k=0;k<4;k++) v+=a[k*4+r]*b[c*4+k];
        t[c*4+r]=v;
    }
    memcpy(out,t,sizeof(t));
}
static void normalize_quat(float q[4]) {
    float n=sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    if(n<1.0e-8f) { q[0]=q[1]=q[2]=0.0f;q[3]=1.0f;return; }
    for(int i=0;i<4;i++) q[i]/=n;
}
static void slerp(const float a[4],const float b[4],float t,float out[4]) {
    float q[4],dot=0.0f;
    for(int i=0;i<4;i++) dot+=a[i]*b[i];
    if(dot<0.0f) { dot=-dot;for(int i=0;i<4;i++) q[i]=-b[i]; }
    else memcpy(q,b,sizeof(q));
    if(dot>0.9995f) {
        for(int i=0;i<4;i++) out[i]=a[i]+t*(q[i]-a[i]);
        normalize_quat(out);return;
    }
    if(dot>1.0f) dot=1.0f;
    float theta=acosf(dot),s=sinf(theta);
    float wa=sinf((1.0f-t)*theta)/s,wb=sinf(t*theta)/s;
    for(int i=0;i<4;i++) out[i]=wa*a[i]+wb*q[i];
    normalize_quat(out);
}
static void compose(const PoeAnimTRS *trs,float out[16]) {
    float q[4];memcpy(q,trs->rotation,sizeof(q));normalize_quat(q);
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float sx=trs->scale[0],sy=trs->scale[1],sz=trs->scale[2];
    poe_anim_identity(out);
    out[0]=(1-2*y*y-2*z*z)*sx; out[1]=(2*x*y+2*z*w)*sx; out[2]=(2*x*z-2*y*w)*sx;
    out[4]=(2*x*y-2*z*w)*sy; out[5]=(1-2*x*x-2*z*z)*sy; out[6]=(2*y*z+2*x*w)*sy;
    out[8]=(2*x*z+2*y*w)*sz; out[9]=(2*y*z-2*x*w)*sz; out[10]=(1-2*x*x-2*y*y)*sz;
    out[12]=trs->translation[0];out[13]=trs->translation[1];out[14]=trs->translation[2];
}
int poe_anim_validate(const PoeAnimSkeleton *s,const PoeAnimClip *c) {
    if(!s||!c||!s->bones||s->bone_count==0||s->bone_count>POE_ANIM_MAX_BONES||
       c->track_count>POE_ANIM_MAX_TRACKS||c->duration<0.0f||!isfinite(c->duration)||
       (c->track_count && !c->tracks)) return 0;
    for(uint32_t i=0;i<s->bone_count;i++) {
        const PoeAnimBone *b=&s->bones[i];
        if(b->parent < -1 || b->parent >= (int)i || !finite_trs(&b->bind_pose)) return 0;
        for(int k=0;k<16;k++) if(!isfinite(b->inverse_bind[k])) return 0;
    }
    uint8_t seen[POE_ANIM_MAX_BONES]={0};
    for(uint32_t i=0;i<c->track_count;i++) {
        const PoeAnimTrack *t=&c->tracks[i];
        if(t->bone_index>=s->bone_count||seen[t->bone_index]||!t->keys||
           t->key_count==0||t->key_count>POE_ANIM_MAX_KEYS) return 0;
        seen[t->bone_index]=1;
        float previous=-INFINITY;
        for(uint32_t k=0;k<t->key_count;k++) {
            if(!isfinite(t->keys[k].time)||t->keys[k].time<0.0f||
               t->keys[k].time>c->duration||t->keys[k].time<previous||
               !finite_trs(&t->keys[k].value)) return 0;
            previous=t->keys[k].time;
        }
    }
    return 1;
}
static PoeAnimTRS sample_track(const PoeAnimTrack *track,float time) {
    if(track->key_count==1||time<=track->keys[0].time) return track->keys[0].value;
    uint32_t last=track->key_count-1;
    if(time>=track->keys[last].time) return track->keys[last].value;
    uint32_t hi=1;
    while(hi<track->key_count && track->keys[hi].time<time) hi++;
    const PoeAnimKey *a=&track->keys[hi-1],*b=&track->keys[hi];
    float span=b->time-a->time,t=span>0.0f?(time-a->time)/span:0.0f;
    PoeAnimTRS out;
    for(int i=0;i<3;i++) {
        out.translation[i]=a->value.translation[i]+(b->value.translation[i]-a->value.translation[i])*t;
        out.scale[i]=a->value.scale[i]+(b->value.scale[i]-a->value.scale[i])*t;
    }
    slerp(a->value.rotation,b->value.rotation,t,out.rotation);
    return out;
}
int poe_anim_build_skin_matrices(const PoeAnimSkeleton *s,const PoeAnimClip *c,
                                 float time,float *out,uint32_t capacity) {
    float global[POE_ANIM_MAX_BONES][16],local[16],pose[POE_ANIM_MAX_BONES][16];
    if(!out||!isfinite(time)||!poe_anim_validate(s,c)||capacity<s->bone_count) return 0;
    if(c->duration>0.0f) {
        if(c->loop) { time=fmodf(time,c->duration);if(time<0.0f)time+=c->duration; }
        else { if(time<0.0f)time=0.0f;if(time>c->duration)time=c->duration; }
    } else time=0.0f;
    for(uint32_t i=0;i<s->bone_count;i++) pose[i][0]=0.0f;
    PoeAnimTRS sampled[POE_ANIM_MAX_BONES];
    for(uint32_t i=0;i<s->bone_count;i++) sampled[i]=s->bones[i].bind_pose;
    for(uint32_t i=0;i<c->track_count;i++) sampled[c->tracks[i].bone_index]=sample_track(&c->tracks[i],time);
    for(uint32_t i=0;i<s->bone_count;i++) {
        compose(&sampled[i],local);
        int parent=s->bones[i].parent;
        if(parent<0) memcpy(global[i],local,sizeof(local));
        else multiply(global[i],global[parent],local);
        multiply(pose[i],global[i],s->bones[i].inverse_bind);
        memcpy(out+i*16,pose[i],16*sizeof(float));
    }
    return 1;
}
