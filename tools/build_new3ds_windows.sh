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
pkgs=(git make cmake ninja curl tar xz patch diffutils mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-7zip)
if ! pacman -Q "${pkgs[@]}" >/dev/null 2>&1; then
    echo "Preparing MSYS2 host packages; first setup may require restarting this builder."
    # MSYS2 does not support partial updates.
    pacman -Syu --noconfirm
    pacman -S --needed --noconfirm "${pkgs[@]}"
fi
export PATH="/ucrt64/bin:/usr/bin:$dkp/devkitARM/bin:$dkp/tools/bin:$dkp/portlibs/3ds/bin:$PATH"
export CMAKE_GENERATOR=Ninja
export CC=gcc CXX=g++
export DEVKITPRO="$dkp" DEVKITARM="$dkp/devkitARM"
jobs=2
args=("$@")
for ((i=0;i+1<${#args[@]};++i)); do
    if [[ "${args[i]}" == --jobs ]]; then jobs="${args[i+1]}"; fi
done
[[ "$jobs" =~ ^[1-8]$ ]] || { echo "Invalid job count." >&2; exit 2; }
command -v gcc g++ cmake ninja python
sevenzip="$(command -v 7z || command -v 7zz || command -v 7za)"
mkdir -p build/windows-ffmpeg-source
if [[ ! -f build/windows-ffmpeg-source/configure ]]; then
    curl -fL --retry 3 https://ffmpeg.org/releases/ffmpeg-7.1.2.tar.xz -o build/windows-ffmpeg-7.1.2.tar.xz
    tar -xJf build/windows-ffmpeg-7.1.2.tar.xz --strip-components=1 -C build/windows-ffmpeg-source
fi
# FFmpeg configure needs POSIX paths and the native host compiler.
# V19.1: isolate corrected ATRAC3P configuration from historical incomplete caches.
avprefix=build/windows-avcodec-v19-1
if ! bash tools/verify_psp_avcodec.sh "$avprefix"; then
    bash tools/build_psp_avcodec.sh build/windows-ffmpeg-source "$avprefix" "$jobs"
fi
# CMake and Python are native Windows executables; use Windows-style paths.
export DEVKITPRO="$(cygpath -m "$dkp")" DEVKITARM="$(cygpath -m "$dkp/devkitARM")"
# The Windows-native host CMake is required for host tools; devkitPro requires
# the MSYS CMake for cross compilation. Keep the two environments separate.
export PSP_ARM_CMAKE_WRAPPER="$(cygpath -m "$PWD/tools/build_arm_msys_cmake.sh")"
export PSP_MSYS_BASH="$(cygpath -m /usr/bin/bash.exe)"
# Avoid an inherited CMake generator from a former Windows/Docker checkout.
bash tools/verify_psp_avcodec.sh "$avprefix"
python tools/build_psp_aot.py "$(cygpath -m "$iso")" --out build/psp-aot-local --devkitpro "$DEVKITPRO" --7z "$(cygpath -m "$sevenzip")" --ffmpeg-prefix "$(cygpath -m "$PWD/$avprefix")" "${args[@]}" </dev/null

