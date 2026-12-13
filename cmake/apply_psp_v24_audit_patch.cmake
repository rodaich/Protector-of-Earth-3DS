# Audit only. Every original EDRAM write remains authoritative.
set(_v24_h "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include/psprecomp/guest_memory.hpp")
set(_v24_c "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/src/guest_memory.cpp")
file(READ "${_v24_h}" _h)
if(NOT _h MATCHES "PSP_V24_VRAM_AUDIT")
  set(_old [=[    enum class VramWriteKind { Cpu, Color, Depth };]=])
  set(_new [=[    enum class VramWriteKind { Cpu, Color, Depth };
#ifdef PSP_V24_AUDIT
    // PSP_V24_VRAM_AUDIT. Observe CPU/HLE mapping requests, not individual
    // reads via an already acquired raw pointer. Never infer safety from zero.
    struct V24Audit {std::uint64_t external_accesses{},external_bytes{},ge_accesses{},scanout_accesses{};};
    mutable V24Audit v24_audit{};
    bool v24_audit_enabled{};
    mutable unsigned v24_origin{};
    struct V24Scope {
        GuestMemory &mem; unsigned prior; bool enabled;
        V24Scope(GuestMemory &m,unsigned origin) noexcept:mem(m),prior(m.v24_origin),enabled(m.v24_audit_enabled){if(enabled)m.v24_origin=origin;}
        ~V24Scope(){if(enabled)mem.v24_origin=prior;}
    };
    void v24_note(std::uint32_t address,std::size_t length) const noexcept {
        if(!v24_audit_enabled || !length || !is_vram_window(canonical(address)))return;
        if(v24_origin==1u) {++v24_audit.ge_accesses;return;}
        if(v24_origin==2u) {++v24_audit.scanout_accesses;return;}
        ++v24_audit.external_accesses;v24_audit.external_bytes+=length;
    }
#endif]=])
  string(FIND "${_h}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V24 GuestMemory header drift")
  endif()
  string(REPLACE "${_old}" "${_new}" _h "${_h}")
  file(WRITE "${_v24_h}" "${_h}")
endif()
file(READ "${_v24_c}" _c)
if(NOT _c MATCHES "PSP_V24_VRAM_AUDIT")
  function(_audit OLD NEW)
    string(FIND "${_c}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V24 GuestMemory audit drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _next "${_c}")
    set(_c "${_next}" PARENT_SCOPE)
  endfunction()
  _audit([=[GuestMemory::ResolvedAddress GuestMemory::resolve(std::uint32_t address, std::size_t length) const {]=] [=[GuestMemory::ResolvedAddress GuestMemory::resolve(std::uint32_t address, std::size_t length) const {
#ifdef PSP_V24_AUDIT
    // PSP_V24_VRAM_AUDIT
    v24_note(address,length);
#endif]=])
  _audit([=[const std::uint8_t *GuestMemory::raw_pointer(std::uint32_t address, std::size_t length) const noexcept {]=] [=[const std::uint8_t *GuestMemory::raw_pointer(std::uint32_t address, std::size_t length) const noexcept {
#ifdef PSP_V24_AUDIT
    v24_note(address,length);
#endif]=])
  foreach(_width 8 16 32)
    math(EXPR _bytes "${_width} / 8")
    set(_anchor "std::uint${_width}_t GuestMemory::aot_load${_width}_slow(std::uint32_t address) const {")
    _audit("${_anchor}" "${_anchor}\n#ifdef PSP_V24_AUDIT\n    v24_note(address,${_bytes}u);\n#endif")
  endforeach()
  _audit([=[const std::vector<std::uint8_t> &GuestMemory::vram_bytes() const noexcept { return vram_; }]=] [=[const std::vector<std::uint8_t> &GuestMemory::vram_bytes() const noexcept {
#ifdef PSP_V24_AUDIT
    v24_note(kVramPhysicalBase,vram_.size());
#endif
    return vram_;
}]=])
  file(WRITE "${_v24_c}" "${_c}")
endif()
set(_interpreter "${BEN10_P3P3DS_ROOT}/core/src/interpreter.cpp")
file(READ "${_interpreter}" _i)
configure_file("${BEN10_ROOT}/runtime/ben10/psp_ge_v24.hpp" "${BEN10_P3P3DS_ROOT}/core/src/psp_ge_v24.hpp" COPYONLY)
if(NOT _i MATCHES "PSP_V24_HOT_PC")
  set(_old [=[    while (executed_ - start < max_instructions) {]=])
  set(_new [=[    while (executed_ - start < max_instructions) {
#ifdef PSP_GE_V24
        // PSP_V24_HOT_PC: sample sparingly, no SD I/O on the hot path.
        if((executed_ & 1023u)==0u) ben10::v24::hot_pc.note(ctx.pc);
#endif]=])
  string(FIND "${_i}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V24 interpreter sampling drift")
  endif()
  string(REPLACE "${_old}" "${_new}" _i "${_i}")
  set(_i "#include \"psp_ge_v24.hpp\"\n${_i}")
  file(WRITE "${_interpreter}" "${_i}")
endif()
