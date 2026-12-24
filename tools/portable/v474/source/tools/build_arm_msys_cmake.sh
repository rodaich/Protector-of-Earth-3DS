#!/usr/bin/env bash
set -euo pipefail
export DEVKITPRO="$(cygpath -u "$DEVKITPRO")"
export DEVKITARM="$(cygpath -u "$DEVKITARM")"
export PATH="/usr/bin:$DEVKITARM/bin:$DEVKITPRO/tools/bin:$DEVKITPRO/portlibs/3ds/bin:$PATH"
unset CC CXX
args=()
while (( $# )); do
    case "$1" in
        -S|-B|--build)
            args+=("$1" "$(cygpath -u "$2")")
            shift 2 ;;
        -DCMAKE_TOOLCHAIN_FILE=*|-DBEN10_AOT_DIR=*|-DPSP_FFMPEG_PREFIX=*|-DPSP_V174_PAIR_DIR=*|-DBEN10_MAKEROM=*|-DBEN10_RSF_FILE=*|-DBEN10_BANNER_FILE=*)
            key="${1%%=*}"; value="${1#*=}"
            if [[ -n "$value" ]]; then value="$(cygpath -u "$value")"; fi
            args+=("$key=$value")
            shift ;;
        *) args+=("$1"); shift ;;
    esac
done
echo "ARM11: using MSYS CMake and Ninja (devkitPro)"
exec /usr/bin/cmake "${args[@]}"
