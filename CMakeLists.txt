cmake_minimum_required(VERSION 3.20)
project(ProtectorOfEarthBen10 LANGUAGES C CXX)
include(CTest)

# Reuse only the generic PSPRecomp framework from the pinned upstream submodule.
option(BEN10_BUILD_PSPRECOMP_TESTS "Build the upstream PSPRecomp regression tests" OFF)
set(PSPRECOMP_BUILD_TESTS ${BEN10_BUILD_PSPRECOMP_TESTS} CACHE BOOL "" FORCE)
set(PSPRECOMP_BUILD_PROFILE_TESTS OFF CACHE BOOL "" FORCE)
set(PSPRECOMP_PROFILE "" CACHE STRING "" FORCE)
include(cmake/apply_psprecomp_code_section_patch.cmake)
include(cmake/apply_psprecomp_break_patch.cmake)
include(cmake/apply_psprecomp_module_info_gp_patch.cmake)
add_subdirectory(third_party/P3P3DS/recomp/PSPRecomp PSPRecomp)

set(BEN10_BOOT_ELF "" CACHE FILEPATH "BOOT.BIN extracted from the user's ULUS10307 ISO")
set(BEN10_LOAD_BASE "0x08804000" CACHE STRING "PSP PRX load base; provisional for Ben 10")
set(BEN10_AOT_UNIT_SPAN "16384" CACHE STRING "AOT translation unit span in bytes")
set(BEN10_AOT_OUTPUT "${CMAKE_BINARY_DIR}/ben10-aot" CACHE PATH "Generated Ben 10 AOT C++")

if(BEN10_BOOT_ELF)
    if(NOT EXISTS "${BEN10_BOOT_ELF}")
        message(FATAL_ERROR "BEN10_BOOT_ELF does not exist: ${BEN10_BOOT_ELF}")
    endif()
    file(MAKE_DIRECTORY "${BEN10_AOT_OUTPUT}")
    set(BEN10_AOT_REPORT "${BEN10_AOT_OUTPUT}/auto_codegen_report.json")
    set(BEN10_AOT_REGISTRY "${BEN10_AOT_OUTPUT}/generated_registry.cpp")
    set(BEN10_AOT_HEADER "${BEN10_AOT_OUTPUT}/generated_units.hpp")
    add_custom_command(
        OUTPUT "${BEN10_AOT_REPORT}" "${BEN10_AOT_REGISTRY}" "${BEN10_AOT_HEADER}"
        COMMAND "$<TARGET_FILE:psp_recomp>" "${BEN10_BOOT_ELF}" --auto
                "${BEN10_AOT_OUTPUT}" "${BEN10_LOAD_BASE}" "${BEN10_AOT_UNIT_SPAN}"
        DEPENDS psp_recomp "${BEN10_BOOT_ELF}"
        COMMENT "Generating exploratory Ben 10 AOT code from BOOT.BIN"
        VERBATIM
    )
    add_custom_target(ben10_aot DEPENDS
        "${BEN10_AOT_REPORT}" "${BEN10_AOT_REGISTRY}" "${BEN10_AOT_HEADER}")
else()
    add_custom_target(ben10_aot
        COMMAND "${CMAKE_COMMAND}" -E echo
                "Set -DBEN10_BOOT_ELF=/path/to/extracted/BOOT.BIN to generate AOT."
        VERBATIM)
endif()

message(STATUS "This configuration builds PSPRecomp and optional Ben 10 AOT only.")
message(STATUS "It does NOT build a playable 3DSX/CIA until the Ben 10 runtime profile exists.")


# Reuse the game-independent PSP HLE services from the pinned MIT P3P3DS
# submodule, but deliberately omit its P3P-specific HLE aggregator/overrides.
option(BEN10_BUILD_REUSABLE_PSP_HLE "Build reusable PSP HLE modules for Ben 10" ON)
if(BEN10_BUILD_REUSABLE_PSP_HLE)
    set(BEN10_P3P3DS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/P3P3DS")
    if(NOT EXISTS "${BEN10_P3P3DS_ROOT}/cmake/p3p3ds_sources.cmake")
        message(FATAL_ERROR "Pinned P3P3DS submodule is missing; initialize submodules recursively.")
    endif()

    include(cmake/apply_psp_thread_lifecycle_patch.cmake)
    include(cmake/apply_psp_io_safety_patch.cmake)
    include(cmake/apply_psp_iso_bounds_patch.cmake)
    include("${BEN10_P3P3DS_ROOT}/cmake/p3p3ds_sources.cmake")
    # Keep the generic ModuleMgr implementation available to the Ben 10
    # profile, but exclude the Persona 3 aggregator and its title overrides.
    list(REMOVE_ITEM P3P3DS_CORE_SOURCES
        "core/src/hle/hle_modules.cpp"
    )
    list(TRANSFORM P3P3DS_CORE_SOURCES PREPEND "${BEN10_P3P3DS_ROOT}/")

    add_library(ben10_psp_hle_core STATIC
        ${P3P3DS_CORE_SOURCES}
        runtime/ben10/ben10_hle_modules.cpp
        runtime/ben10/ben10_hle_services.cpp
        runtime/ben10/psp_ge_hle_renderer.cpp
    )
    target_compile_features(ben10_psp_hle_core PUBLIC cxx_std_20)
    target_include_directories(ben10_psp_hle_core PUBLIC
        "${BEN10_P3P3DS_ROOT}/core/include"
        "${BEN10_P3P3DS_ROOT}/recomp/PSPRecomp/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/runtime/ben10"
        "${CMAKE_CURRENT_SOURCE_DIR}/3ds-test/source"
    )
    target_link_libraries(ben10_psp_hle_core PUBLIC psprecomp_core)

    message(STATUS "Ben 10 PSP HLE core enabled from pinned P3P3DS reusable modules.")
    message(STATUS "P3P3DS-specific HLE aggregator and title overrides are excluded; generic ModuleMgr is enabled selectively.")

    if(BUILD_TESTING)
        add_executable(ben10_hle_services_test tests/ben10_hle_services_test.cpp)
        target_link_libraries(ben10_hle_services_test PRIVATE ben10_psp_hle_core)
        add_test(NAME ben10_hle_services_test COMMAND ben10_hle_services_test)
    endif()
endif()


# Portable GE CPU frontend. The Citro3D sink remains a 3DS-only target; this
# library can execute display lists against the same PspMemory used by Allegrex.
add_library(ben10_ge_core STATIC
    3ds-test/source/poe_ge_exec.c
    3ds-test/source/poe_ge_address.c
    3ds-test/source/poe_ge_state.c
    3ds-test/source/poe_ge_vertex.c
    3ds-test/source/poe_ge_float.c
    3ds-test/source/poe_ge_matrix.c
    3ds-test/source/poe_psp_gum.c
    3ds-test/source/poe_ge_pipeline.c
    3ds-test/source/poe_ge_primitive.c
    3ds-test/source/poe_ge_transform.c
    3ds-test/source/poe_ge_morph.c
    3ds-test/source/poe_ge_texture.c
)
target_include_directories(ben10_ge_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/3ds-test/source")
target_link_libraries(ben10_ge_core PUBLIC m)
if(TARGET ben10_psp_hle_core)
    target_link_libraries(ben10_psp_hle_core PUBLIC ben10_ge_core)
endif()

# Portable Allegrex integer interpreter plus the PSP-memory-backed GE runtime.
add_library(ben10_allegrex_core STATIC
    runtime/ben10/allegrex_core.cpp
    runtime/ben10/psp_memory.cpp
    runtime/ben10/psp_machine.cpp
    runtime/ben10/psp_runtime_extensions.cpp
    runtime/ben10/psp_ge_runtime.cpp
)
target_compile_features(ben10_allegrex_core PUBLIC cxx_std_17)
target_include_directories(ben10_allegrex_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/runtime/ben10"
    "${CMAKE_CURRENT_SOURCE_DIR}/3ds-test/source"
)
target_link_libraries(ben10_allegrex_core PUBLIC ben10_ge_core)

if(BUILD_TESTING)
    add_executable(psprecomp_code_section_test tests/psprecomp_code_section_test.cpp)
    target_compile_features(psprecomp_code_section_test PRIVATE cxx_std_20)
    target_link_libraries(psprecomp_code_section_test PRIVATE psprecomp_core)
    add_test(NAME psprecomp_code_section_test COMMAND psprecomp_code_section_test)

    add_executable(ben10_allegrex_core_test tests/allegrex_core_test.cpp)
    target_link_libraries(ben10_allegrex_core_test PRIVATE ben10_allegrex_core)
    add_test(NAME ben10_allegrex_core_test COMMAND ben10_allegrex_core_test)

    add_executable(ben10_psp_memory_test tests/psp_memory_test.cpp)
    target_link_libraries(ben10_psp_memory_test PRIVATE ben10_allegrex_core)
    add_test(NAME ben10_psp_memory_test COMMAND ben10_psp_memory_test)
    add_executable(ben10_psp_machine_test tests/psp_machine_test.cpp)
    target_link_libraries(ben10_psp_machine_test PRIVATE ben10_allegrex_core)
    add_test(NAME ben10_psp_machine_test COMMAND ben10_psp_machine_test)

    add_executable(ben10_psp_runtime_extensions_test tests/psp_runtime_extensions_test.cpp)
    target_link_libraries(ben10_psp_runtime_extensions_test PRIVATE ben10_allegrex_core)
    add_test(NAME ben10_psp_runtime_extensions_test COMMAND ben10_psp_runtime_extensions_test)

    add_executable(ben10_psp_runtime_package_test tests/psp_runtime_package_test.cpp)
    target_link_libraries(ben10_psp_runtime_package_test PRIVATE ben10_allegrex_core)
    add_test(NAME ben10_psp_runtime_package_test COMMAND ben10_psp_runtime_package_test)

    add_executable(ben10_psp_ge_runtime_test tests/psp_ge_runtime_test.cpp)
    target_link_libraries(ben10_psp_ge_runtime_test PRIVATE ben10_allegrex_core)
    add_test(NAME ben10_psp_ge_runtime_test COMMAND ben10_psp_ge_runtime_test)
endif()

# Interpreter <-> HLE bridge: routes PspMachine syscalls into the PSPRecomp /
# P3P3DS HLE registry and shares GuestMemory with the CPU.
if(TARGET ben10_psp_hle_core)
    add_library(ben10_psp_machine_hle STATIC runtime/ben10/psp_machine_hle_bridge.cpp)
    target_compile_features(ben10_psp_machine_hle PUBLIC cxx_std_20)
    target_link_libraries(ben10_psp_machine_hle PUBLIC ben10_allegrex_core ben10_psp_hle_core)

    if(BUILD_TESTING)
        add_executable(ben10_psp_machine_hle_bridge_test tests/psp_machine_hle_bridge_test.cpp)
        target_link_libraries(ben10_psp_machine_hle_bridge_test PRIVATE ben10_psp_machine_hle)
        add_test(NAME ben10_psp_machine_hle_bridge_test COMMAND ben10_psp_machine_hle_bridge_test)
    endif()
endif()


if(BUILD_TESTING)
    add_executable(psp_ge_performance_test tests/psp_ge_performance_test.cpp)
    target_include_directories(psp_ge_performance_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/runtime/ben10")
    add_test(NAME psp_ge_performance_test COMMAND psp_ge_performance_test)
endif()
