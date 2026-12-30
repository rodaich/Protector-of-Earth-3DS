# V1188 — script record length provenance

The original relocated descriptor pointer targets reveal a concrete record
length relationship: the second original u32 header field counts words and
its four-times value lands at an independently relocated subsequent boundary.
Only records whose bounded endpoints corroborate that relationship are
accepted. The first header field has no asserted meaning. All 177 original
R4S archives were examined: 7,263 such records in 169 archives, zero
overlapping accepted records, 3,820,115 record words and 6,618 distinct exact
raw-record hashes. 778 records contain observed original source PC matches.
This establishes record boundaries, not executable-only contents.

The cross-check with the stronger original source provenance gives 3,997
guest PCs and 1,045,691 observed VM word visits (68.93% of the original
combat interval) inside the bounded records. 550,975 visits have conservative
candidate fixed-width original opcode semantics. Exact original entry points
and control flow must still be established before compiling complete
scripts. Raw original metadata/words and file identities remain private.
No game payload or music is distributed; counts are not FPS improvements.
