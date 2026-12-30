# V1191 — optional offline original script-record index in the builder

The builder can produce a compact PSPSWAD1 metadata index from the user's
own verified loose ISO resources. It indexes independently relocated,
exact original record lengths and exact raw-record hashes, not original
script bytecode or media. Whole FileInfo SHA and source offsets identify
the original archive; equal FileInfo identities are deduplicated only when
all metadata agrees. The index has an authenticated SHA-256 payload and
bounded little-endian tables. The C++ reader verifies file bounds and
payload identity, then performs bounded archive/record lookup without
loading the entire index into general heap.

An optional --offline-script-index builder flag runs this on the PC,
uses the original ISO and verified-resource index/schema hashes to
reuse an unchanged result, and adds the sidecar to the existing atomic
SD manifest (including 3DSX-only update layouts). The default builder
and its existing original resources remain unchanged. No user runtime
consumes the index until the separate V1190 load-time binding and
original native script execution/guard are validated. This is not a
released new builder or a measured FPS improvement.
