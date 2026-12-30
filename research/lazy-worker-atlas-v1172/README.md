# V1172: lazy immutable atlas selection on existing copy workers

Move the source-candidate lookup and exact comparison into the existing
disjoint snapshot-copy partitions. The main game owner only freezes the
immutable atlas address window, then uses the existing paused-writer
copy/join protocol. No owner proof, no new worker, no guest writes or
runtime memory exposure. Each partition verifies its entire slice against
live RAM. A failed slice rejects the whole range and the owner copies
the original bytes. When two workers touch one range they calculate
the same frozen immutable pointer and publish it atomically. Other
ranges use original copy. Finalization occurs only after worker join.

Fixed atlas geometry-only route: raw texture bank disabled; absent base
or disabled flag retains the prior path. The host test covers 500
concurrent plans, 6,000 exact ranges, split boundaries and mismatch copy
fallback. Actual ARM11 strict original replay and isolated FPS tests
are required; no speed claim from host validation.

Original replay validation passed and the owner selection was reduced substantially. The clean benchmark remained below the baseline, therefore no production flags are changed.
