v41_replace(_cpp [=[if(it->second.stable_checks<3u)]=] [=[if(it->second.stable_checks<8u)]=])
v41_replace(_cpp [=[v44_fast_?2u+(((canonical>>4)^(canonical>>8)^(canonical>>12))&1u):1u]=] [=[v44_fast_?(it->second.stable_checks>=8u?6u:2u)+(((canonical>>4)^(canonical>>8)^(canonical>>12))&1u):1u]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
