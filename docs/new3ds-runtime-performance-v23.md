# V23 — reduce duplicated fragment work and isolate native submission cost

V22 processed 1,691 guest callbacks in 500.59 seconds; V20 processed 1,694 in
500.83 seconds. The V22 texel memo hit rate was 11.6%, so further guessing at
cache size is not justified. The same original disc is a read-only workload.
V22 logged 161 texture-budget fallbacks and 784 no-geometry scanouts.

V23 synchronous adds exact sprite row shading reuse for magnified textured
sprites (source span verified disjoint from both targets; no replacement or
depth test), removes a second identical depth read following the existing
early test, and specializes ordinary source-alpha blending with the same
integer truncation. No GPU readback approximation or game content changes.
All new raster shortcuts are disabled in worker builds.

A runtime opt-in file ge-scanout-only.flag in the report directory selects
the authoritative software EDRAM presentation path and entirely disables
duplicate native geometry and texture submission. This is a diagnostic
control, not a claim that all GPU work can safely replace shadow raster.
Default remains hybrid. Both are tested with one identical binary in a
CI matrix; logs label the selected profile. Compare matched callback
counts, scene progression and renderer timings; do not equate callbacks
or repeated frames with gameplay FPS on physical hardware.
