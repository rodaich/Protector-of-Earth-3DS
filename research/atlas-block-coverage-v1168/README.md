# V1168: immutable source coverage instead of repeated range lookup

An alternate proof structure for the same original source atlas. Exact
32-byte coverage is remembered in four 32-bit words per watched 4 KiB page,
rather than relying on one exact address/length key. Overlapping original
query ranges can reuse verified bytes. Every dirty page invalidates all
its coverage and an escaped mutable pointer conservatively refuses proof.
Partial edges are independently compared within the authorized atlas
span. Any audit mismatch revokes all active owner proof flags before
snapshot workers run. Unknown spans retain the original path.

The host randomized test covers 400,000 exact queries, dirty writes, restored
bytes and escaped pages. This is correctness evidence, not a real game
performance claim. Actual ARM11 original replay, independent audit and
clean comparative measurement are required before any release.

Actual original-replay audit and fast validation passed, but the isolated benchmark did not improve FPS. Keep this research disabled in a production profile.
