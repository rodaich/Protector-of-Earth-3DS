#!/usr/bin/env bash
# Native Windows build via standalone MSYS2/UCRT64 and official devkitPro.
# No Docker, WSL, VM, external ISO delivery or commercial assets.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ $# -lt 2 ]]; then echo "Usage: build_new3ds_windows.sh DEVKITPRO_DIR ISO [builder options]" >&2; exit 2; fi
dkp="$(cygpath -u "$1")"
iso="$(cygpath -u "$2")"
shift 2
[[ "${MSYSTEM:-}" == UCRT64 ]] || { echo "Launch MSYS2 UCRT64, not MSYS or MINGW64." >&2; exit 2; }
[[ -f "$dkp/devkitARM/bin/arm-none-eabi-gcc.exe" && -f "$dkp/cmake/3DS.cmake" ]] || { echo "Install official devkitPro with 3DS Development." >&2; exit 2; }
[[ -f "$iso" ]] || { echo "ISO not found." >&2; exit 2; }
if [[ "$PWD" == *" "* || "$dkp" == *" "* ]]; then echo "Use source and devkitPro paths without spaces." >&2; exit 2; fi
echo PSPR_SAFE_TO_CANCEL
export PATH="/ucrt64/bin:/usr/bin:$dkp/devkitARM/bin:$dkp/tools/bin:$dkp/portlibs/3ds/bin:$PATH"
export CMAKE_GENERATOR=Ninja
unset CC CXX CMAKE_TOOLCHAIN_FILE CMAKE_PREFIX_PATH CMAKE_MAKE_PROGRAM
export DEVKITPRO="$dkp" DEVKITARM="$dkp/devkitARM"
jobs=2
args=("$@")
for ((i=0;i+1<${#args[@]};++i)); do
    if [[ "${args[i]}" == --jobs ]]; then jobs="${args[i+1]}"; fi
done
[[ "$jobs" =~ ^[1-8]$ ]] || { echo "Invalid job count." >&2; exit 2; }
command -v python /usr/bin/cmake /usr/bin/ninja
sevenzip="$(command -v 7z || command -v 7zz || command -v 7za)"
avprefix="$PWD/av"
# CMake and Python are native Windows executables; use Windows-style paths.
export DEVKITPRO="$(cygpath -m "$dkp")" DEVKITARM="$(cygpath -m "$dkp/devkitARM")"
# The Windows-native host CMake is required for host tools; devkitPro requires
# the MSYS CMake for cross compilation. Keep the two environments separate.
export PSP_ARM_CMAKE_WRAPPER="$(cygpath -m "$PWD/tools/build_arm_msys_cmake.sh")"
export PSP_MSYS_BASH="$(cygpath -m /usr/bin/bash.exe)"
# Avoid an inherited CMake generator from a former Windows/Docker checkout.
bash tools/verify_psp_avcodec.sh "$avprefix"
python tools/build_psp_aot.py "$(cygpath -m "$iso")" --recompiler "$PWD/psp_recomp.exe" --devkitpro "$DEVKITPRO" --7z "$(cygpath -m "$sevenzip")" --ffmpeg-prefix "$(cygpath -m "$avprefix")" "${args[@]}" </dev/null

