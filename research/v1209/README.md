# Fast-only pointer page registry (V1209)
V1207 replaces the dense page-slot index with a direct resident page
pointer and returns only the native block ID on its hot path. Pointer
ownership is process-lifetime, the registry cannot be copied or moved,
and every page pointer is removed before generation invalidation/reuse.
Original live instruction/target/PC guards remain mandatory. The
bounded 64-page pool falls back if exhausted. Host synthetic alias,
overlap, reuse, shared-page and pool tests passed; actual decoder replay
matched V1206/old lookup for all 6,091 live PCs and all eight million
word-aligned addresses in the original 32 MiB guest range. Six bound
maps, 128 hit PCs/69,397 observed visits, 24 peak pages, no refused pool.
Actual V1207 private emitted code passed devkitARM syntax check. Actual
P hash, binding proof and isolated FPS comparison remain required.
