#!/usr/bin/env bash
# Generic local converter; does not download or package any game resources.
# Caller provides the same unpacked FFmpeg 7.1.2 source already bundled by builder.
set -euo pipefail
[[ $# -ge 3 && $# -le 4 ]] || { echo 'usage: build_host_converter.sh FFmpeg-source cache-prefix atrac_cache_host.c [jobs]' >&2;exit 2; }
src=$(cd "$1" && pwd);mkdir -p "$2";prefix=$(cd "$2"&& pwd);converter=$(cd "$(dirname "$3")"&&pwd)/$(basename "$3");jobs=${4:-2}
[[ -f "$src/configure" && -f "$converter" ]]
key=$( { printf '%s\n' 'FFmpeg 7.1.2 exact scalar ATRAC cache v1' "$prefix"; sha256sum "$src/configure" "$converter" "$0"; gcc --version; } |sha256sum|cut -c1-32)
suffix=;system_libs=()
case "$(gcc -dumpmachine)" in *mingw*)suffix=.exe;system_libs=(-lbcrypt);;esac
printf 'Local ATRAC host target: %s\n' "$(gcc -dumpmachine)"
exe="$prefix/atrac-cache-host$suffix"
if [[ -s "$exe" && -s "$prefix/complete" && $(cat "$prefix/complete") == "$key" ]];then echo "Local ATRAC converter cache HIT";exit 0;fi
rm -f "$prefix/complete";mkdir -p "$prefix/build";cd "$prefix/build"
"$src/configure" --prefix="$prefix" --disable-shared --enable-static --disable-everything --enable-decoder=atrac3,atrac3p --disable-network --disable-autodetect --disable-programs --disable-doc --disable-avdevice --disable-avformat --disable-avfilter --disable-swscale --disable-swresample --disable-postproc --disable-pthreads --disable-runtime-cpudetect --disable-asm --disable-inline-asm --disable-debug --enable-small --extra-cflags='-ffp-contract=off -fno-fast-math'
grep -Eq '^#define CONFIG_ATRAC3P_DECODER[[:space:]]+1' config_components.h
make -j"$jobs";make install
gcc -std=gnu17 -O2 -ffp-contract=off -fno-fast-math -I"$prefix/include" "$converter" "$prefix/lib/libavcodec.a" "$prefix/lib/libavutil.a" -lm "${system_libs[@]}" -o "$exe"
[[ -s "$exe" ]];printf '%s\n' "$key" > "$prefix/complete"
printf 'Local ATRAC converter ready: %s\n' "$exe"
