#!/usr/bin/env bash
set -euo pipefail
prefix="${1:?FFmpeg prefix required}"
: "${DEVKITPRO:?Set DEVKITPRO}"
nm="${DEVKITARM:-$DEVKITPRO/devkitARM}/bin/arm-none-eabi-nm"
[[ -s "$prefix/lib/libavcodec.a" && -s "$prefix/lib/libavutil.a" ]] || exit 1
symbols=$("$nm" -g --defined-only "$prefix/lib/libavcodec.a")
for decoder in h264 atrac3 atrac3p; do
  if ! grep -Eq "[[:space:]]ff_${decoder}_decoder$" <<<"$symbols"; then
    echo "Missing decoder: $decoder" >&2
    exit 1
  fi
done
echo "Verified FFmpeg archive: H264, ATRAC3 and ATRAC3plus"
