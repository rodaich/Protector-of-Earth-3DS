# V1192 — native source block planning inside verified original records

Uses the exact original 3/4-word source provenance, the V1188 structural
record boundaries and conservative original VM instruction widths. Only
strict original one-word closed handler bodies and the now verified
original opcode66 subtype7 are candidates. Adjacent instructions require an
actual observed sequential successor in the original trace. The planner
does not reinterpret unknown opcodes, infer all words are code, skip
original state or assume stable guest addresses.

Private owner-local planning output deduplicates concrete original word
sequences by SHA and retains their source-record hash and offset for a
future builder-generated native block table. Counts are potential
overlapping observations, not wall-time/FPS. Runtime binding of original
FileInfo load addresses (V1190), exact live code/dispatch-table/lifetime
guards and original architecture and gameplay tests are prerequisites
before executing the generated blocks.
