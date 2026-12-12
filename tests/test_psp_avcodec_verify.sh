#!/usr/bin/env bash
set -euo pipefail
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
export DEVKITPRO="$root" DEVKITARM="$root/devkitARM"
mkdir -p "$DEVKITARM/bin" "$root/prefix/lib"
printf x > "$root/prefix/lib/libavcodec.a"
printf x > "$root/prefix/lib/libavutil.a"
cat > "$DEVKITARM/bin/arm-none-eabi-nm" <<'NM'
#!/bin/sh
printf '00000000 D ff_h264_decoder\n'
if [ "${FULL_CODECS:-0}" = 1 ]; then
  printf '00000000 D ff_atrac3_decoder\n00000000 D ff_atrac3p_decoder\n'
fi
NM
chmod +x "$DEVKITARM/bin/arm-none-eabi-nm"
if bash tools/verify_psp_avcodec.sh "$root/prefix"; then exit 1; fi
FULL_CODECS=1 bash tools/verify_psp_avcodec.sh "$root/prefix"
