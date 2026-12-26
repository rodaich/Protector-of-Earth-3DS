"""Render only exact original HUD packets to native lower display.
Unknown packets, menus, depth/clipped draws retain original top rendering."""
from pathlib import Path
import sys
cp,hp=map(Path,sys.argv[1:3]);c=cp.read_text();h=hp.read_text()
def one(s,a,b):
 assert s.count(a)==1,(a[:100],s.count(a));return s.replace(a,b)
if 'psp_hud_router_v789.hpp' not in h:
 h=one(h,'#include "psp_raw_vertex_v491.hpp"','#include "psp_hud_router_v789.hpp"\n#include "psp_raw_vertex_v491.hpp"')
 a='    bool read_top_screen(std::vector<std::uint8_t> &rgb);'
 h=one(h,a,a+'''
    bool enable_hud789(const char* rules);
    void hud789_arrows();
    const std::array<std::uint64_t,8>& hud789_draws() const noexcept { return hud789_draws_; }
    std::uint64_t hud789_frames() const noexcept { return hud789_frames_; }
''')
 a='    C3D_RenderTarget *top_{};'
 h=one(h,a,a+'''
    C3D_RenderTarget *hud789_bottom_{};
    psp::v789::Router hud789_router_;
    bool hud789_drawn_{},hud789_last_visible_{};
    std::uint32_t hud789_roles_{};
    std::array<std::uint64_t,8> hud789_draws_{};
    std::uint64_t hud789_frames_{};
    bool hud789_anchor_{},hud789_energy_seen_{};
    float hud789_energy_{};
    psp::v789::Rule hud789_dynamic_icon_{};
    std::vector<Vertex> hud789_decor_;
''')
 hp.write_text(h)
if 'GpuRenderer::enable_hud789' not in c:
 a='C3D_Mtx screen_projection() {'
 pos=c.index(a);end=c.index('\n} // namespace',pos)
 c=c[:end]+'''
C3D_Mtx hud789_projection() {
    C3D_Mtx m;
    Mtx_OrthoTilt(&m,0.f,320.f,240.f,0.f,0.f,1.f,true);
    return m;
}
'''+c[end:]
 a='void GpuRenderer::begin_frame() {'
 c=one(c,a,'''bool GpuRenderer::enable_hud789(const char* rules) {
    if(!hud789_router_.load(rules))return false;
    hud789_bottom_=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,-1);
    if(!hud789_bottom_)return false;
    C3D_RenderTargetSetOutput(hud789_bottom_,GFX_BOTTOM,GFX_LEFT,kTransferFlags);
    // Native labels and touch arrows, constructed once. Values always
    // come from original HUD geometry, never synthetic counters.
    auto quad=[&](float x,float y,float w,float h,std::uint8_t r,std::uint8_t g,std::uint8_t b,std::uint8_t a){
        const Vertex q[4]={{x,y,.5f,1.f,0,0,r,g,b,a},{x+w,y,.5f,1.f,0,0,r,g,b,a},{x,y+h,.5f,1.f,0,0,r,g,b,a},{x+w,y+h,.5f,1.f,0,0,r,g,b,a}};
        for(unsigned i:{0u,1u,2u,2u,1u,3u})hud789_decor_.push_back(q[i]);
    };
    auto glyph=[](char ch)->std::array<unsigned,7>{
        switch(ch){
        case 'V':return{17,17,17,17,17,10,4};
        case 'I':return{31,4,4,4,4,4,31};
        case 'D':return{30,17,17,17,17,17,30};
        case 'A':return{14,17,17,31,17,17,17};
        case 'E':return{31,16,16,30,16,16,31};
        case 'N':return{17,25,21,19,17,17,17};
        case 'R':return{30,17,17,30,20,18,17};
        case 'G':return{14,17,16,23,17,17,14};
        case 'X':return{17,17,10,4,10,17,17};
        case 'P':return{30,17,17,30,16,16,16};
        default:return{};
        }
    };
    auto label=[&](const char*text,float x,float y){
        for(;*text;++text,x+=6.f){
            const auto bits=glyph(*text);
            for(unsigned row=0;row<7;++row)for(unsigned col=0;col<5;){
                if(!(bits[row]&(16u>>col))){++col;continue;}
                const unsigned start=col;
                while(col<5&&(bits[row]&(16u>>col)))++col;
                quad(x+float(start),y+float(row),float(col-start),1.f,208,230,215,255);
            }
        }
    };
    label("VIDA",8.f,153.f);label("ENERGIA",8.f,183.f);label("XP",8.f,216.f);
    quad(56.f,178.f,236.f,16.f,41,64,49,255);
    quad(58.f,180.f,232.f,12.f,13,27,19,255);
    quad(16.f,140.f,288.f,1.f,44,89,61,230);
    psp::v789::enabled.store(true,std::memory_order_relaxed);
    return true;
}
void GpuRenderer::hud789_arrows() {
    if(!hud789_bottom_)return;
    std::uint32_t first=0;const unsigned decor_count=static_cast<unsigned>(hud789_decor_.size());
    const unsigned energy_count=hud789_energy_seen_?6u:0u;
    Vertex* v=alloc_vertices(6u+decor_count+energy_count,first);
    if(!v)return;
    // Native touch arrows, not fabricated game state. Real original HUD
    // sprites and bars are rendered separately with their original textures.
    constexpr std::uint8_t r=72,g=220,b=126,a=255;
    v[0]={36.f,88.f,.5f,1.f,0.f,0.f,r,g,b,a};
    v[1]={66.f,66.f,.5f,1.f,0.f,0.f,r,g,b,a};
    v[2]={66.f,110.f,.5f,1.f,0.f,0.f,r,g,b,a};
    v[3]={284.f,88.f,.5f,1.f,0.f,0.f,r,g,b,a};
    v[4]={254.f,110.f,.5f,1.f,0.f,0.f,r,g,b,a};
    v[5]={254.f,66.f,.5f,1.f,0.f,0.f,r,g,b,a};
    std::copy(hud789_decor_.begin(),hud789_decor_.end(),v+6);
    if(energy_count){
        const float right=58.f+232.f*std::clamp(hud789_energy_,0.f,1.f);
        const Vertex q[4]={{58.f,180.f,.5f,1.f,0,0,72,220,126,255},{right,180.f,.5f,1.f,0,0,72,220,126,255},{58.f,192.f,.5f,1.f,0,0,72,220,126,255},{right,192.f,.5f,1.f,0,0,72,220,126,255}};
        unsigned n=6u+decor_count;
        for(unsigned i:{0u,1u,2u,2u,1u,3u})v[n++]=q[i];
    }
    C3D_FrameDrawOn(hud789_bottom_);
    for(unsigned i=0;i<6;++i)C3D_TexEnvInit(C3D_GetTexEnv(i));
    auto*env=C3D_GetTexEnv(0);C3D_TexEnvSrc(env,C3D_Both,GPU_PRIMARY_COLOR);C3D_TexEnvFunc(env,C3D_Both,GPU_REPLACE);
    C3D_AlphaTest(false,GPU_ALWAYS,0);
    C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
    C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_CullFace(GPU_CULL_NONE);
    C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,0,0);
    set_matrix(u_.screen,hud789_projection());use_screen_vertices(1.f,1.f);use_buffer(Layout::Screen);
    C3D_DrawArrays(GPU_TRIANGLES,static_cast<int>(first),static_cast<int>(6u+decor_count+energy_count));
    bound_=nullptr;bound_screen_=false;state_valid_=false;fast_valid_=false;bound_tex_=nullptr;model_screen_bound_=false;
}
'''+a)
 a='    C3D_RenderTargetDelete(top_);'
 c=one(c,a,'''    if(hud789_bottom_)C3D_RenderTargetDelete(hud789_bottom_);
    psp::v789::visible.store(false,std::memory_order_relaxed);
    psp::v789::enabled.store(false,std::memory_order_relaxed);
'''+a)
 a='    ge::decode_screen_vertices(memory, regs, count, vertex_address, index_address, screen_);'
 c=one(c,a,a+'''
    const psp::v789::Rule* hud789_rule=nullptr;
    if(hud789_bottom_&&layout.through&&!clear_mode&&textured&&tex&&last_texture_&&
       &last_texture_->tex==tex&&!on(regs,0x23)&&count<=64u) {
        psp::v789::Bounds bounds{};
        if(psp::v789::Router::bounds(screen_,count,bounds)) {
            const auto sca=r24(regs,0xD4),scb=r24(regs,0xD5);
            // Fail open on any partially scissored draw; no invisible
            // clipping loss or overfilled bars from a missing scissor.
            // The original round Omnitrix is drawn from -3,-6 to 99,96.
            // Only an exact identified overlay may cross the source viewport
            // edge; the complete original quad now fits the bottom screen.
            const auto keyhash=last_texture_->hash;
            const bool circular=keyhash==0x2b1c0b0148b062b2ull||keyhash==0x97690d9d31aa9423ull||
                keyhash==0xa78d23c0f988e0b5ull||keyhash==0x89bf5a68d353cf61ull;
            const bool original_clip=(sca&1023u)==0u&&((sca>>10)&1023u)==0u&&
                (scb&1023u)>=479u&&((scb>>10)&1023u)>=271u;
            if((bounds.x0>=float(sca&1023u)&&bounds.y0>=float((sca>>10)&1023u)&&
               bounds.x1<=float((scb&1023u)+1u)&&bounds.y1<=float(((scb>>10)&1023u)+1u))||
               (circular&&original_clip&&hud789_anchor_)) {
                const auto ti=ge::texture_info(regs);
                const psp::v789::Key key{last_texture_->hash,vtype,static_cast<std::uint32_t>(prim),count,ti.width,ti.height,ti.format};
                const auto*rule=hud789_router_.match(key,bounds);
                if(rule&&rule->role==4u&&!hud789_anchor_)rule=nullptr;
                // An unknown alien face may use another original texture.
                // Only after the exact base packet, in the *exact* original
                // icon slot, allow the same 64x64 HUD-face geometry.
                if(!rule&&hud789_anchor_&&key.vtype==0x800102u&&key.prim==4u&&key.count==4u&&key.width==64u&&key.height==64u&&key.format==4u&&
                   std::fabs(bounds.x0-23.f)<=1.f&&std::fabs(bounds.x1-74.f)<=1.f&&
                   std::fabs(bounds.y0-19.f)<=1.f&&std::fabs(bounds.y1-70.f)<=1.f&&
                   bounds.u0>=-.51f&&bounds.u1<=64.51f&&bounds.v0>=-.51f&&bounds.v1<=64.51f){
                    hud789_dynamic_icon_.role=0;hud789_dynamic_icon_.sx=1.5f;hud789_dynamic_icon_.sy=1.5f;
                    hud789_dynamic_icon_.tx=88.f;hud789_dynamic_icon_.ty=10.f;rule=&hud789_dynamic_icon_;
                }
                if(rule&&psp::v789::Router::move(screen_,count,*rule)){
                    hud789_rule=rule;
                    if(key.hash==0xd3d0e5535c281834ull)hud789_anchor_=true;
                    // Green hourglass is the original depleting Omnitrix
                    // energy graphic. The separate meter uses its observed
                    // original extent, not a guessed guest state variable.
                    if(rule->role==3u){hud789_energy_=std::clamp((bounds.y1-bounds.y0)/49.f,0.f,1.f);hud789_energy_seen_=true;}
                }
            }
        }
    }
''')
 a='    if (emitted == 0u) return;\n    model_screen_bound_=false;\n    set_matrix(u_.screen, target_projection());'
 c=one(c,a,'''    if (emitted == 0u) return;
    model_screen_bound_=false;
    if(hud789_rule){
        C3D_FrameDrawOn(hud789_bottom_);
        if(!hud789_drawn_)C3D_RenderTargetClear(hud789_bottom_,C3D_CLEAR_ALL,0x0B1510FFu,0);
        hud789_drawn_=true;
        hud789_roles_|=1u<<hud789_rule->role;
        ++hud789_draws_[hud789_rule->role];
        // The screen target switch and possible arena flush must not reuse
        // stale PSP framebuffer fragment, texture or scissor state.
        set_texture_params(tex,regs);
        apply_fragment_state(regs,true,false,sprites);
        C3D_TexBind(0,tex);
        C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,0,0);
        C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
        set_matrix(u_.screen,hud789_projection());
    }else set_matrix(u_.screen, target_projection());''')
 a='    C3D_DrawArrays(GPU_TRIANGLES, static_cast<int>(first), static_cast<int>(emitted));'
 c=one(c,a,a+'''
    if(hud789_rule){
        bound_=nullptr;bound_screen_=false;state_valid_=false;fast_valid_=false;bound_tex_=nullptr;model_screen_bound_=false;
    }
''')
 a='    C3D_FrameDrawOn(top_);\n    bound_ = nullptr;'
 c=one(c,a,'''    if(hud789_bottom_){
        const bool show=hud789_drawn_&&hud789_anchor_;
        if(show){++hud789_frames_;hud789_arrows();}
        else if(!hud789_drawn_&&hud789_last_visible_){
            C3D_FrameDrawOn(hud789_bottom_);C3D_RenderTargetClear(hud789_bottom_,C3D_CLEAR_ALL,0x0B1510FFu,0);
        }
        hud789_last_visible_=show;
        psp::v789::visible.store(show,std::memory_order_relaxed);
        hud789_drawn_=false;hud789_roles_=0;hud789_anchor_=false;hud789_energy_seen_=false;
    }
'''+a)
 cp.write_text(c)
print('V789 generic exact HUD packet routing, lower native target and original texture drawing')
