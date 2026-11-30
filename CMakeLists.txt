cmake_minimum_required(VERSION 3.20)
project(ProtectorOfEarthBen10 LANGUAGES C CXX)

# Reuse only the generic PSPRecomp framework from the pinned upstream submodule.
option(BEN10_BUILD_PSPRECOMP_TESTS "Build the upstream PSPRecomp regression tests" OFF)
set(PSPRECOMP_BUILD_TESTS ${BEN10_BUILD_PSPRECOMP_TESTS} CACHE BOOL "" FORCE)
set(PSPRECOMP_BUILD_PROFILE_TESTS OFF CACHE BOOL "" FORCE)
set(PSPRECOMP_PROFILE "" CACHE STRING "" FORCE)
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
