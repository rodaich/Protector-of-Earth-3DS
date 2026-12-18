string(PREPEND _cpp "#include \"psp_v53.hpp\"\n")
v41_replace(_cpp [=[    std::uint32_t resident_offset=psp::v35::invalid;]=] [=[    auto sequential53=[&](unsigned base){
        auto* dst=reinterpret_cast<std::uint16_t*>(arena_+vertex_bytes_+index_used_)+batch_index_count_;
        const auto size=psp::v53::emit(dst,base,count,prim==ge::Prim::TriangleStrip,prim==ge::Prim::TriangleFan);
        batch_index_count_+=size;triangles+=size/3;++psp::v53::draws;
    };
    std::uint32_t resident_offset=psp::v35::invalid;]=])
v41_replace(_cpp [=[        ge::append_triangles(prim,count,[&](std::uint32_t i) {]=] [=[        if(!isize)sequential53(first);
        else ge::append_triangles(prim,count,[&](std::uint32_t i) {]=])
v41_replace(_cpp [=[        ge::append_triangles(prim, count, [base](std::uint32_t i) { return static_cast<std::uint16_t>(base + i); }, tri);]=] [=[        sequential53(base);]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
