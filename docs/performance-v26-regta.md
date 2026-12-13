# V26 — REGTA-inspired native texture reuse and streaming
Reference: https://github.com/Epic0522/REGTA-3DSPort-Complete (README and public game README).
REGTA is a native source port, unlike this PSP AOT/HLE runtime. Its native texture
cache, reduced material state churn, limited streaming workloads,
and host audio preprocessing are useful design references. Its legacy compiler,
MVD requirement, original graphics assets and unrelated engine changes are not
transferred. No REGTA source or game data is copied.

V25 observed first gameplay environment (selective profile captures 850–1330,
human-verified HUD and scene). The QA OCR missed it. Save data actually
completed (3 writes/76475 bytes, 150334 us writes total), while shadow raster
time was 601983302 us and native preparation 56624868 us. This is Azahar
interpreter timing, not physical New 3DS/AOT FPS.

V26 changes:
- reuse two decoded texture working sets across synchronous GE draw calls;
  bounded ~200 KiB heap (two 64 KiB source snapshots, two 4096-slot
  tag+color arrays and palettes). Full format/layout/palette/source comparison
  on each draw; lazy decode only accessed texels. Existing disjoint live-view
  proof required; overlapping EDRAM, unsupported views, allocation failure,
  and larger textures retain fallback. No guest writes removed.
- warm 64–512 KiB streaming reads already entirely resident in ISO cache
  served from RAM; a partially cached read retains original contiguous/plan
  policy. No extra disk prefetch or lossy file conversion.
- existing V25 flags, AOT profile, LTO, packed resource preparation preserved;
  Windows profile 26, no Docker. V26 texture flag gives an otherwise
  identical texture comparison (v26-legacy-textures.flag). The unvalidated GE
  worker does not enable the persistent texture working set.
- QA captures and marks HUD-based gameplay candidates, with human visual
  confirmation still required. Menu/first gameplay stats separate.
- Future: direct native GPU backend requires correct deferred EDRAM readback
  and all transfer/depth/stencil/CPU access semantics. Do not declare that
  removing CPU shadow would preserve game correctness. An offline texture or
  ADPCM conversion needs a verified asset/container parser and compatible
  runtime adapter; blindly altering packed PSP files can break offsets and
  codec timing. Existing HLE ATRAC and native clock/L2 retained.
