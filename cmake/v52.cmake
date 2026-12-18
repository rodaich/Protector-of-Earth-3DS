string(PREPEND _cpp "#include \"psp_v52.hpp\"\n")
v41_replace(_cpp [=[if(psp::v44::pack(layout,src,n,dst,stride,defaults,rgba,blank.weights))]=] [=[if(psp::v52::split.run(n,[&](unsigned first,unsigned amount){
                    return psp::v44::pack(layout,src+first*layout.size,amount,dst+first*stride,stride,defaults,rgba,blank.weights);
                }))]=])
v41_replace(_cpp [=[const std::uint32_t run_limit=(v43_temporal_&&!v44_fast_)?256u:kRunVertices;]=] [=[const std::uint32_t run_limit=(v43_temporal_&&!v44_fast_)?256u:2u*kRunVertices;]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
