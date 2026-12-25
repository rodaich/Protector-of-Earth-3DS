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
if [[ "${PSPRECOMP_OFFLINE:-0}" == 1 ]]; then
    echo "Portable offline: usando apenas ferramentas incluídas."
    test -f /psprecomp-offline/ffmpeg-7.1.2.tar.xz
    test -f /psprecomp-offline/makerom.zip
    sha256sum -c /psprecomp-offline/download-sha256.txt
    # The offline root deliberately does not contain a CI-generated GPG
    # private keyring. Validate actual executable availability, not sync databases.
    for tool in /usr/bin/bash.exe /usr/bin/cmake.exe /usr/bin/ninja.exe /usr/bin/make.exe /ucrt64/bin/gcc.exe /ucrt64/bin/g++.exe /ucrt64/bin/cmake.exe /ucrt64/bin/ninja.exe /ucrt64/bin/python.exe; do
        test -x "$tool" || { echo "Portable tool missing: $tool" >&2; exit 2; }
    done
elif ! pacman -Q "${pkgs[@]}" >/dev/null 2>&1; then
    echo "Preparing MSYS2 host packages; first setup may require restarting this builder."
    # MSYS2 does not support partial updates.
    pacman -Syu --noconfirm
    pacman -S --needed --noconfirm "${pkgs[@]}"
fi
echo PSPR_SAFE_TO_CANCEL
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
# Shared dependency cache across builder source revisions. Never reuse a
# partially extracted source or an incompatible toolchain/configuration.
dep_root="$(dirname "$PWD")/deps-pspr"
mkdir -p "$dep_root"
ffsrc="$dep_root/ffmpeg-7.1.2"
if [[ ! -f "$ffsrc/.pspr-complete" ]]; then
    stage="$(mktemp -d "$dep_root/ffmpeg-stage.XXXXXX")"
    if [[ "${PSPRECOMP_OFFLINE:-0}" == 1 ]];then
        cp /psprecomp-offline/ffmpeg-7.1.2.tar.xz "$stage/source.tar.xz"
    else
        curl -fL --retry 3 https://ffmpeg.org/releases/ffmpeg-7.1.2.tar.xz -o "$stage/source.tar.xz"
    fi
    mkdir "$stage/src"
    tar -xJf "$stage/source.tar.xz" --strip-components=1 -C "$stage/src"
    test -f "$stage/src/configure"
    touch "$stage/src/.pspr-complete"
    if [[ -d "$ffsrc" ]]; then rm -rf "$ffsrc"; fi
    mv "$stage/src" "$ffsrc"; rm -rf "$stage"
fi
avkey="$( { sha256sum tools/build_psp_avcodec.sh tools/verify_psp_avcodec.sh; "$DEVKITARM/bin/arm-none-eabi-gcc" --version; printf '%s\n' "$DEVKITARM"; } | sha256sum | cut -c1-20)"
avprefix="$dep_root/avcodec-$avkey"
# The fully packaged distribution may include ARM libraries built and checked
# with this same Windows toolchain. Fall back to the bundled source if missing.
if [[ "${PSPRECOMP_OFFLINE:-0}" == 1 && -d /psprecomp-offline/avcodec ]] && bash tools/verify_psp_avcodec.sh /psprecomp-offline/avcodec;then
    avprefix=/psprecomp-offline/avcodec
fi
if ! bash tools/verify_psp_avcodec.sh "$avprefix"; then
    echo "FFmpeg cache MISS"
    bash tools/build_psp_avcodec.sh "$ffsrc" "$avprefix" "$jobs"
else
    echo "FFmpeg cache HIT"
fi
# Optional portable local ATRAC converter (same bundled FFmpeg source).
if printf '%s\n' "${args[@]}" | grep -Fxq -- '--v539-native';then
    hostprefix="$dep_root/atrac-host-v581"
    if bash tools/build_host_converter.sh "$ffsrc" "$hostprefix" tools/atrac_cache_host.c "$jobs" && test -x "$hostprefix/atrac-cache-host.exe";then
        export PSPR_ATRAC_HOST="$(cygpath -m "$hostprefix/atrac-cache-host.exe")"
    else
        echo 'Optional ATRAC cache converter unavailable; original decoder retained.'
    fi
fi
# Native New3DS CIA packager: official pinned Project_CTR version, no game
# files downloaded. A caller-supplied makerom path is still honored.
need_cia=0
has_makerom=0
for arg in "${args[@]}"; do
    [[ "$arg" != --new3ds-cia ]] || need_cia=1
    [[ "$arg" != --makerom ]] || has_makerom=1
done
if [[ "$need_cia" == 1 && "$has_makerom" == 0 ]]; then
    makerom_dir="$dep_root/makerom-v0.18.4"
    mkdir -p "$makerom_dir"
    makerom_path="$makerom_dir/makerom.exe"
    if ! python tools/ensure_makerom_v200.py "$(cygpath -m "$makerom_path")"; then
        makerom_zip="$(mktemp "$makerom_dir/makerom.XXXXXX.zip")"
        if [[ "${PSPRECOMP_OFFLINE:-0}" == 1 ]];then
            cp /psprecomp-offline/makerom.zip "$makerom_zip"
        else
            curl -fL --retry 3 https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.18.4/makerom-v0.18.4-win_x86_64.zip -o "$makerom_zip"
        fi
        python tools/ensure_makerom_v200.py "$(cygpath -m "$makerom_path")" --archive "$(cygpath -m "$makerom_zip")"
        rm -f "$makerom_zip"
    fi
    args+=(--makerom "$(cygpath -m "$makerom_path")")
fi
# CMake and Python are native Windows executables; use Windows-style paths.
export DEVKITPRO="$(cygpath -m "$dkp")" DEVKITARM="$(cygpath -m "$dkp/devkitARM")"
# The Windows-native host CMake is required for host tools; devkitPro requires
# the MSYS CMake for cross compilation. Keep the two environments separate.
export PSP_ARM_CMAKE_WRAPPER="$(cygpath -m "$PWD/tools/build_arm_msys_cmake.sh")"
export PSP_MSYS_BASH="$(cygpath -m /usr/bin/bash.exe)"
# Avoid an inherited CMake generator from a former Windows/Docker checkout.
bash tools/verify_psp_avcodec.sh "$avprefix"
python tools/build_psp_aot.py "$(cygpath -m "$iso")" --out build/psp-aot-local --devkitpro "$DEVKITPRO" --7z "$(cygpath -m "$sevenzip")" --ffmpeg-prefix "$(cygpath -m "$avprefix")" "${args[@]}" </dev/null

