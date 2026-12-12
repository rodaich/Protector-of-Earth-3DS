#!/usr/bin/env bash
# Build a local, minimal libavcodec/libavutil from an unpacked FFmpeg release.
# No media files are generated or redistributed. Keep FFmpeg's license notices.
set -euo pipefail
if [[ $# -lt 2 ]]; then
  echo "usage: bash tools/build_psp_avcodec.sh /path/to/ffmpeg-source /path/to/output [jobs]" >&2
  exit 2
fi
: "${DEVKITPRO:?Set DEVKITPRO to devkitPro installation}"
: "${DEVKITARM:=$DEVKITPRO/devkitARM}"
script_dir="$(cd "$(dirname "$0")" && pwd)"
src="$(cd "$1" && pwd)"
mkdir -p "$2"
prefix="$(cd "$2" && pwd)"
jobs="${3:-4}"
test -f "$src/configure"
build="$prefix/build"
mkdir -p "$build"
cd "$build"
"$src/configure" \
  --prefix="$prefix" --enable-cross-compile --target-os=none --arch=arm \
  --cpu=arm1176jzf-s --cross-prefix="$DEVKITARM/bin/arm-none-eabi-" \
  --extra-cflags="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mword-relocations -fno-short-enums -ffunction-sections -fdata-sections" \
  --extra-ldflags="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -specs=nosys.specs" \
  --disable-shared --enable-static --disable-everything --enable-decoder=h264,atrac3,atrac3plus \
  --disable-network --disable-autodetect --disable-programs --disable-doc \
  --disable-avdevice --disable-avformat --disable-avfilter --disable-swscale \
  --disable-swresample --disable-postproc --disable-pthreads --disable-runtime-cpudetect \
  --disable-asm --disable-inline-asm --disable-debug --enable-small || { tail -n 100 ffbuild/config.log; exit 1; }
make -j"$jobs"
make install
test -s "$prefix/lib/libavcodec.a"
test -s "$prefix/lib/libavutil.a"
# Archive presence alone is insufficient: old cached H264-only libraries
# silently omitted ATRAC. Verify decoder registration objects before use.
bash "$script_dir/verify_psp_avcodec.sh" "$prefix"
printf 'AVC prefix: %s\n' "$prefix"

