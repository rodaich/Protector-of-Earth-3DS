from pathlib import Path
import sys
c,h=map(Path,sys.argv[1:]);s=c.read_text();t=h.read_text()
def one(v,a,b):
 assert v.count(a)==1,(a[:100],v.count(a));return v.replace(a,b,1)
def cpp(a,b):
 global s;s=one(s,a,b)
def hpp(a,b):
 global t;t=one(t,a,b)
hpp('int raw_scale496{-1};','int raw_scale496{-1}, raw_uv16_502{-1},raw_weight16_502{-1};')
hpp('std::array<int,2> raw_fixed495_{{-1,-1}};','std::array<int,6> raw_fixed495_{{-1,-1,-1,-1,-1,-1}};\n    bool raw_uv16_502_{},raw_weight16_502_{};\n    std::uint32_t raw_material502_{};')
cpp('u_.raw_scale496=loc("raw_scale496");','u_.raw_scale496=loc("raw_scale496");u_.raw_uv16_502=loc("raw_uv16_502");u_.raw_weight16_502=loc("raw_weight16_502");')
cpp('bool weights[2]{false,false};','bool loaded502[6]{};raw_uv16_502_=raw_weight16_502_=false;')
cpp('a.fmt==psp::v491::Format::S16?GPU_SHORT:GPU_UNSIGNED_BYTE;','(a.fmt==psp::v491::Format::S16||a.fmt==psp::v491::Format::U16)?GPU_SHORT:GPU_UNSIGNED_BYTE;')
cpp('if(a.shader_reg>=4u)weights[a.shader_reg-4u]=true;','''loaded502[a.shader_reg]=true;
        if(a.shader_reg==2u&&a.fmt==psp::v491::Format::U16)raw_uv16_502_=true;
        if(a.shader_reg>=4u&&a.fmt==psp::v491::Format::U16)raw_weight16_502_=true;''')
cpp('for(unsigned j=0;j<2;++j)if(!weights[j])raw_fixed495_[j]=AttrInfo_AddFixed(&raw_attr495_,4+j);','for(unsigned j=0;j<6;++j)if(!loaded502[j])raw_fixed495_[j]=AttrInfo_AddFixed(&raw_attr495_,j);')
cpp('    use_buffer(batch_layout_);','''    use_buffer(batch_layout_);
    if(batch_layout_==Layout::Raw495&&raw_fixed495_[3]>=0){
        const auto v=raw_material502_;
        C3D_FixedAttribSet(raw_fixed495_[3],float(v&255u),float((v>>8)&255u),float((v>>16)&255u),float(v>>24));
    }''')
cpp('    set_uniform(u_.raw_scale496,1.f,1.f,1.f,1.f);','    set_uniform(u_.raw_scale496,1.f,1.f,1.f,1.f);\n    set_bool(u_.raw_uv16_502,false);set_bool(u_.raw_weight16_502,false);')
cpp('''    if(raw_mode495_ && layout.pos_format&&layout.normal_format&&(layout.uv_format==1u||layout.uv_format==3u)&&
       layout.color_format==7u&&(!layout.weights||layout.weight_format==1u||layout.weight_format==3u)&&
       (!layout.weights||layout.weights==4u||layout.weights==8u)&&layout.morphs==1u&&!layout.through&&''','''    // Four original format signatures audited in V484; no speculative formats.
    const unsigned sig502=layout.pos_format|(layout.normal_format<<2u)|(layout.uv_format<<4u)|(layout.color_format<<6u)|(layout.weights<<9u)|(layout.weight_format<<13u);
    if(raw_mode495_ && (sig502==483u||sig502==39u||sig502==20519u||sig502==499u)&&
       layout.morphs==1u&&!layout.through&&''')
cpp('const bool raw495=raw_mode495_==2u&&raw_source495&&u_.raw_scale496>=0;','const bool raw495=raw_mode495_==2u&&raw_source495&&u_.raw_scale496>=0&&u_.raw_uv16_502>=0&&u_.raw_weight16_502>=0;')
cpp('''    if(batch_active_&&((batch_layout_==Layout::Raw495)!=raw495||
       (raw495&&raw_vtype495_!=vtype495))){''','''    const std::uint32_t material502=layout.color_format>=4u?0u:(r24(regs,0x55)|((r24(regs,0x58)&255u)<<24));
    if(batch_active_&&((batch_layout_==Layout::Raw495)!=raw495||
       (raw495&&(raw_vtype495_!=vtype495||raw_material502_!=material502)))){''')
cpp('if(raw495)configure_raw495(raw_plan495,vtype495);','if(raw495){configure_raw495(raw_plan495,vtype495);raw_material502_=material502;}')
cpp('''            if(raw495)set_uniform(u_.raw_scale496,raw_scale496_[0],raw_scale496_[1],raw_scale496_[2],raw_scale496_[3]);
            else set_uniform(u_.raw_scale496,1.f,1.f,1.f,1.f);''','''            if(raw495)set_uniform(u_.raw_scale496,raw_scale496_[0],raw_scale496_[1],raw_scale496_[2],raw_scale496_[3]);
            else set_uniform(u_.raw_scale496,1.f,1.f,1.f,1.f);
            set_bool(u_.raw_uv16_502,raw495&&raw_uv16_502_);
            set_bool(u_.raw_weight16_502,raw495&&raw_weight16_502_);''')
c.write_text(s);h.write_text(t);print("V502 exact four audited layouts; fixed normal and batch material + unsigned16")
