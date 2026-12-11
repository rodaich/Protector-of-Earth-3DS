#!/usr/bin/env bash
# Run inside devkitPro devkitARM container or an equivalent local environment.
# The original ISO is read-only. Generated game-specific code stays local.
set -euo pipefail
cd "$(dirname "$0")/.."
test $# -ge 1 || { echo "Usage: bash tools/build_new3ds_native.sh /path/game.iso [builder options]"; exit 2; }
: "${DEVKITPRO:?devkitPro required}"
mkdir -p build/new3ds-ffmpeg-source
if [[ ! -f build/new3ds-ffmpeg-source/configure ]]; then
  curl -fL --retry 3 https://ffmpeg.org/releases/ffmpeg-7.1.2.tar.xz -o build/ffmpeg-7.1.2.tar.xz
  tar -xJf build/ffmpeg-7.1.2.tar.xz --strip-components=1 -C build/new3ds-ffmpeg-source
fi
if [[ ! -s build/new3ds-avcodec/lib/libavcodec.a || ! -s build/new3ds-avcodec/lib/libavutil.a ]]; then
  bash tools/build_psp_avcodec.sh build/new3ds-ffmpeg-source build/new3ds-avcodec 3
fi
python3 tools/build_psp_aot.py "$@" --ffmpeg-prefix "$PWD/build/new3ds-avcodec"
