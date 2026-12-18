v41_replace(_cpp [=[psp::v40::signature_build(sig_,sig_words,emit_signature);]=] [=[psp::v40::signature_build(batch_sig_,sig_words,emit_signature);]=])
v41_replace(_cpp [=[        batch_sig_ = sig_;]=] [=[        // V54: batch_sig_ already holds the exact state after flush_batch().]=])
v41_replace(_cpp [=[        const auto effect_layout=ge::vertex_layout(r24(regs,0x12));]=] [=[        const auto effect_type=r24(regs,0x12);
        if(effect_type!=cached_vtype_){
            cached_layout_=ge::vertex_layout(effect_type);
            cached_vtype_=effect_type;
        }
        const auto& effect_layout=cached_layout_;]=])
v41_replace(_cpp [=[    const auto layout = cached_layout_;]=] [=[    const auto& layout = cached_layout_;]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
