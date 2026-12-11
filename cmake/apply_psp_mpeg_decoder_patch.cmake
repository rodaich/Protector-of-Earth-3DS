# A real H.264 decoder needs the initial SPS/PPS/IDR access unit.
# Preserve the guest-facing first-decode zero-picture result.
set(_mpeg "${BEN10_P3P3DS_ROOT}/core/src/hle/mpeg.cpp")
file(READ "${_mpeg}" _mpeg_src)
if(NOT _mpeg_src MATCHES "PSP_AVC_PRIME_DECODER")
  set(_old [=[            if (inst->video_pipeline_primed && m.contains(buffer, 4u)) {
                if (st->decoder->decode_video(inst->last_video, m, m.load32(buffer), width, 3u)) pictures = 1;
            }]=])
  set(_new [=[            // PSP_AVC_PRIME_DECODER
            if (m.contains(buffer, 4u)) {
                const auto output=inst->video_pipeline_primed ? m.load32(buffer) : 0u;
                if (st->decoder->decode_video(inst->last_video, m, output, width, 3u) &&
                    inst->video_pipeline_primed) pictures = 1;
            }]=])
  string(REPLACE "${_old}" "${_new}" _patched "${_mpeg_src}")
  if(_patched STREQUAL _mpeg_src)
    message(FATAL_ERROR "Pinned MPEG decoder hook no longer matches")
  endif()
  file(WRITE "${_mpeg}" "${_patched}")
endif()
