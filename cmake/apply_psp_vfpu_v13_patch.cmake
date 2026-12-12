set(_vfpu "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/allegrex_context.hpp")
file(READ "${_vfpu}" _ctx)
if(NOT _ctx MATCHES "PSP_VFPU_V13")
  string(REPLACE "\r\n" "\n" _ctx "${_ctx}")
  set(_old [=[        const std::uint32_t destination_prefix = vfpu_ctrl[2];
        float value[4]{source[0], Length >= 2u ? source[1] : 0.0f,]=])
  set(_new [=[        const std::uint32_t destination_prefix = vfpu_ctrl[2];
#ifdef PSP_VFPU_V13
        // Preserve input aliasing before writing any guest lane.
        if (destination_prefix == 0u) {
            const float a=source[0], b=Length>=2u?source[1]:0.0f,
                        c=Length>=3u?source[2]:0.0f, d=Length>=4u?source[3]:0.0f;
            vfpu[vfpu_vector_lane_index(VectorRegister,Length,0u)]=a;
            if constexpr(Length>=2u) vfpu[vfpu_vector_lane_index(VectorRegister,Length,1u)]=b;
            if constexpr(Length>=3u) vfpu[vfpu_vector_lane_index(VectorRegister,Length,2u)]=c;
            if constexpr(Length>=4u) vfpu[vfpu_vector_lane_index(VectorRegister,Length,3u)]=d;
            eat_vfpu_prefixes();
            return;
        }
#endif
        float value[4]{source[0], Length >= 2u ? source[1] : 0.0f,]=])
  string(REPLACE "${_old}" "${_new}" _patched "${_ctx}")
  if(_patched STREQUAL _ctx)
    message(FATAL_ERROR "VFPU V13 patch drift")
  endif()
  file(WRITE "${_vfpu}" "${_patched}")
endif()
