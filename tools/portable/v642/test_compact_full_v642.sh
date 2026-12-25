#!/usr/bin/env bash
# Private owner-local cache smoke only: no ARM build, no result asset artifacts.
set -euo pipefail
: "${1:?owner ISO required}" "${2:?work root required}"
iso=$(cygpath -m "$1");work=$(cygpath -u "$2")
export PATH="/ucrt64/bin:/usr/bin:$PATH" CC=gcc CXX=g++
mkdir -p "$work/ffsrc" "$work/host" "$work/resources"
tar -xJf /psprecomp-offline/ffmpeg-7.1.2.tar.xz --strip-components=1 -C "$work/ffsrc"
# This log contains only public codec/toolchain output, no owner data.
if ! bash tools/build_host_converter.sh "$work/ffsrc" "$work/host" tools/atrac_cache_host.c 6 >"$work/host-build.log" 2>&1;then
  echo 'HOST_CONVERTER_BUILD_FAILED';tail -n 50 "$work/host-build.log";exit 2
fi
[[ -x "$work/host/atrac-cache-host.exe" ]] || { echo 'HOST_CONVERTER_EXE_MISSING';ls "$work/host";exit 2; }
echo HOST_CONVERTER_BUILD_PASS
# Reuse production exact loose resource extraction, original ISO stays private.
python -c 'import sys;sys.path.insert(0,"tools");from psp_resource_pack import build_pack;from pathlib import Path; print("resources",build_pack(Path(sys.argv[1]),Path(sys.argv[2]),optimize=True,deduplicate=True,loose=True))' "$iso" "$(cygpath -m "$work/resources")" >"$work/resources.log" 2>&1
# Print only count, not game resource names.
if ! grep '^resources [0-9]' "$work/resources.log";then echo 'RESOURCE_EXTRACTION_LOG_COUNT_UNAVAILABLE';fi
python tools/atrac_cache_inventory_v581.py "$(cygpath -m "$work/resources")" --output "$(cygpath -m "$work/inventory.json")"
python tools/prepare_certified_cache.py prepare "$(cygpath -m "$work/resources")" "$(cygpath -m "$work/inventory.json")" "$(cygpath -m "$work/host/atrac-cache-host.exe")" tools/atrac-cache-certificate-expanded.json "$(cygpath -m "$work/cache")" >"$work/cache-build.log" 2>&1
python -c 'import sys,json;d=json.load(open(sys.argv[1]));print("CACHE_SMOKE tracks",len(d["tracks"]),"bytes",d["bytes"]);assert len(d["tracks"])==347 and d["bytes"]==2018216476' "$(cygpath -m "$work/cache/manifest.json")"
g++ -std=c++17 -O3 -static-libstdc++ -static-libgcc -I runtime/ben10 tools/apz_pack_v641.cpp -o "$work/apz-pack.exe"
python tools/prepare_compact_cache_v641.py "$(cygpath -m "$work/cache")" "$(cygpath -m "$work/apz-pack.exe")" "$(cygpath -m "$work/cache-compact")" --proof "$(cygpath -m "$work/cache-compact/manifest.json")"
python -c 'import sys,json;d=json.load(open(sys.argv[1]));print("APZ_FULL_SMOKE tracks",d["tracks"],"original",d["original_bytes"],"compressed",d["compressed_bytes"]);assert d["tracks"]==347 and d["original_bytes"]==2018216476 and d["compressed_bytes"]<d["original_bytes"]' "$(cygpath -m "$work/cache-compact/manifest.json")"
echo WINDOWS_V642_FULL_APZ_PASS
