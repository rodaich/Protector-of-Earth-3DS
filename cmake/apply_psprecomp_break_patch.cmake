# Add exact Allegrex BREAK decoding and a fail-stop AOT lowering.
# BREAK is an architectural exception, not a NOP and not ordinary unsupported
# arithmetic. Until a PSP exception vector/CP0 model exists, stop at the exact
# instruction and retain its code in the diagnostic instead of executing past it.
set(_root "${CMAKE_CURRENT_LIST_DIR}/..")
set(_decoder "${_root}/third_party/P3P3DS/recomp/PSPRecomp/src/decoder.cpp")
set(_header "${_root}/third_party/P3P3DS/recomp/PSPRecomp/include/psprecomp/decoder.hpp")
set(_codegen "${_root}/third_party/P3P3DS/recomp/PSPRecomp/tools/codegen_main.cpp")
set(_tests "${_root}/third_party/P3P3DS/recomp/PSPRecomp/tests/test_main.cpp")
foreach(_file IN ITEMS "${_decoder}" "${_header}" "${_codegen}" "${_tests}")
  if(NOT EXISTS "${_file}")
    message(FATAL_ERROR "Pinned PSPRecomp BREAK patch source missing: ${_file}")
  endif()
endforeach()

file(READ "${_header}" _h)
string(REPLACE "\r\n" "\n" _h "${_h}")
string(REPLACE "    Syscall,\n    VfpuCross" "    Syscall, Break,\n    VfpuCross" _h_new "${_h}")
if(NOT _h_new STREQUAL _h)
  file(WRITE "${_header}" "${_h_new}")
elseif(NOT _h MATCHES "Syscall, Break")
  message(FATAL_ERROR "PSPRecomp OpcodeKind enum changed; refusing BREAK patch")
endif()

file(READ "${_decoder}" _d)
string(REPLACE "\r\n" "\n" _d "${_d}")
# BREAK raises an exception; it is not a branch and has no delay slot.
# Remove the earlier incorrect control-flow classification if present.
if(_d MATCHES "case OpcodeKind::Jr: case OpcodeKind::Jalr: case OpcodeKind::Syscall: case OpcodeKind::Break:")
  string(REPLACE "case OpcodeKind::Jr: case OpcodeKind::Jalr: case OpcodeKind::Syscall: case OpcodeKind::Break:"
                 "case OpcodeKind::Jr: case OpcodeKind::Jalr: case OpcodeKind::Syscall:"
                 _d "${_d}")
elseif(NOT _d MATCHES "case OpcodeKind::Jr: case OpcodeKind::Jalr: case OpcodeKind::Syscall:")
  message(FATAL_ERROR "PSPRecomp control-flow decoder changed; refusing BREAK patch")
endif()
if(NOT _d MATCHES "case 0x0D: d.kind = OpcodeKind::Break")
  string(REPLACE "case 0x0C: d.kind = OpcodeKind::Syscall; d.mnemonic = \"syscall\"; break;"
                 "case 0x0C: d.kind = OpcodeKind::Syscall; d.mnemonic = \"syscall\"; break;\n        case 0x0D: d.kind = OpcodeKind::Break; d.mnemonic = \"break\"; break;"
                 _d_new "${_d}")
  if(_d_new STREQUAL _d)
    message(FATAL_ERROR "PSPRecomp SPECIAL decoder changed; refusing BREAK patch")
  endif()
  set(_d "${_d_new}")
endif()
file(WRITE "${_decoder}" "${_d}")

file(READ "${_codegen}" _g)
string(REPLACE "\r\n" "\n" _g "${_g}")
set(_old [=[            if (decoded.kind == psprecomp::OpcodeKind::Syscall ||
                decoded.kind == psprecomp::OpcodeKind::Vfpu ||
                decoded.kind == psprecomp::OpcodeKind::Unsupported) {
                body << "    rt.unsupported(" << psprecomp::hex32(pc) << "u, "
                     << psprecomp::hex32(decoded.word) << "u, \""
                     << cpp_escape(decoded.mnemonic) << " not lowered yet\"); return;\n";
                break;
            }
]=])
set(_new [=[            if (decoded.kind == psprecomp::OpcodeKind::Break) {
                const std::uint32_t break_code = (decoded.word >> 6u) & 0xFFFFFu;
                body << "    rt.diagnostic_pc = " << psprecomp::hex32(pc) << "u; "
                     << "rt.event(\"allegrex_break\", {{\"code\", " << break_code
                     << "u}, {\"word\", " << psprecomp::hex32(decoded.word)
                     << "u}}, \"PSP exception-vector delivery is not implemented\"); "
                     << "rt.unsupported(" << psprecomp::hex32(pc) << "u, "
                     << psprecomp::hex32(decoded.word) << "u, \"Allegrex BREAK exception code="
                     << break_code << " (PSP exception-vector dispatch not implemented)\"); return;\n";
                break;
            }
            if (decoded.kind == psprecomp::OpcodeKind::Syscall ||
                decoded.kind == psprecomp::OpcodeKind::Vfpu ||
                decoded.kind == psprecomp::OpcodeKind::Unsupported) {
                body << "    rt.unsupported(" << psprecomp::hex32(pc) << "u, "
                     << psprecomp::hex32(decoded.word) << "u, \""
                     << cpp_escape(decoded.mnemonic) << " not lowered yet\"); return;\n";
                break;
            }
]=])
if(NOT _g MATCHES "Allegrex BREAK exception code=")
  string(REPLACE "${_old}" "${_new}" _g_new "${_g}")
  if(_g_new STREQUAL _g)
    message(FATAL_ERROR "PSPRecomp AOT instruction lowering changed; refusing BREAK patch")
  endif()
  set(_g "${_g_new}")
endif()
file(WRITE "${_codegen}" "${_g}")

file(READ "${_tests}" _t)
string(REPLACE "\r\n" "\n" _t "${_t}")
set(_test_anchor [=[        require(psprecomp::decode_allegrex(0x0000000Fu).kind == psprecomp::OpcodeKind::Sync, "SYNC decode failed");]=])
set(_test_insert [=[        require(psprecomp::decode_allegrex(0x000001CDu).kind == psprecomp::OpcodeKind::Break, "Allegrex BREAK code 7 decode failed");
        require(!psprecomp::decode_allegrex(0x000001CDu).is_control_flow(), "BREAK is an exception, not a control-flow branch");
        require(!psprecomp::decode_allegrex(0x000001CDu).has_delay_slot(), "BREAK must not have a delay slot");
]=])
if(NOT _t MATCHES "Allegrex BREAK code 7 decode failed")
  string(REPLACE "${_test_anchor}" "${_test_anchor}\n${_test_insert}" _t_new "${_t}")
  if(_t_new STREQUAL _t)
    message(FATAL_ERROR "PSPRecomp decoder tests changed; refusing BREAK regression test")
  endif()
  set(_t "${_t_new}")
endif()
file(WRITE "${_tests}" "${_t}")

# Instrument both generated and dynamic HLE import paths. The runner enables
# bounded Runtime events and writes them to boot-report.txt after guest stop.
set(_runtime "${_root}/third_party/P3P3DS/recomp/PSPRecomp/src/runtime.cpp")
file(READ "${_runtime}" _r)
string(REPLACE "\r\n" "\n" _r "${_r}")
set(_invoke_anchor [=[void Runtime::invoke_import(std::string_view library, std::uint32_t nid, AllegrexContext &ctx) {
]=])
set(_invoke_insert [=[void Runtime::invoke_import(std::string_view library, std::uint32_t nid, AllegrexContext &ctx) {
    event("hle_hit", {{"nid", nid}, {"stub", ctx.pc}}, library);
]=])
if(NOT _r MATCHES "void Runtime::invoke_import\(std::string_view library, std::uint32_t nid, AllegrexContext &ctx\) \{[\r\n ]+event\(\"hle_hit\"")
  string(REPLACE "${_invoke_anchor}" "${_invoke_insert}" _r_new "${_r}")
  if(_r_new STREQUAL _r)
    message(FATAL_ERROR "PSPRecomp dynamic HLE import entry changed; refusing instrumentation patch")
  endif()
  set(_r "${_r_new}")
endif()
set(_missing_anchor [=[        stop("Missing HLE import " + library_name + "::" + name);
]=])
set(_missing_insert [=[        event("missing_hle", {{"nid", nid}, {"stub", ctx.pc}}, library_name);
        stop("Missing HLE import " + library_name + "::" + name);
]=])
if(NOT _r MATCHES "event\(\"missing_hle\"")
  string(REPLACE "${_missing_anchor}" "${_missing_insert}" _r_new "${_r}")
  if(_r_new STREQUAL _r)
    message(FATAL_ERROR "PSPRecomp missing-HLE stop path changed; refusing instrumentation patch")
  endif()
  set(_r "${_r_new}")
endif()
file(WRITE "${_runtime}" "${_r}")

message(STATUS "Applied Allegrex BREAK diagnostics and bounded HLE import instrumentation")
