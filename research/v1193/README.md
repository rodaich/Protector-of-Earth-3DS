# V1193 — bounded original archive/guest PC binding registry

A fixed-capacity fast lookup component for a future authenticated script
loader binding. Builder-generated sparse source offsets map to native block
IDs; a per-page registry remembers verified FileInfo destination bases.
Binding requires separately verified original FileInfo identity, exact
bounds and sorted source offsets. Overlap/reuse/free invalidates old
bindings, and page sharing or full tables produce harmless misses and
original-VM fallback rather than speculative execution. Guest code must
still be checked live before entering an actual compiled block.

This component does not itself hook the game or prove allocator lifetime.
The actual load destination/entry correlation is the separate V1190
diagnostic. No FPS claim from this source.
