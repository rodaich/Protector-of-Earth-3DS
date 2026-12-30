# V1161: immutable atlas inverse lookup

A follow-up candidate for the V1158 source-resident path. The snapshot provides
a pointer within the original immutable atlas; that gives an exact offset.
Instead of binary searching eight-word vertex descriptors for every draw,
sort a compact index once by offset, then validate the **entire** original key,
length and bound source record. Preserve tie order and fall back to the original
search if not enabled. No guest instruction, mutable source, texture, audio,
HUD or frame behavior is changed. The host property test covers duplicates,
misses, invalid source IDs, empty tables and maximum capacity. It is not an FPS
measurement. Integrate only after the current isolated V1159/V1160 runs finish.
