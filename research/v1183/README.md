# V1183 — native secondary dispatch for the four observed opcode66 subtypes

V1030 and the current original VM audit identify only subtypes 1, 5, 7 and 15
in the heavy interval (217,121 opcode66 operations; subtype 7 alone 107,440).
After V1182's exact primary/native prefix succeeds, this optional extension
performs the same original relocated secondary table read and transfer count,
then guards the live target against the locally authenticated original table.
Known cases enter their existing original handlers directly; only subtype 7's
original closed table lookup/store is inlined. All other targets, invalid
subtypes and budget limits take original control flow. No original script or
game state is altered. Subtype 1's original native call is not replaced.

Separate full-original and state/store digest audit of secondary dispatch
and original subtype 7 stores is required. Runs only after V1182 exact
architecture verification and its clean tests, with a separate clean
comparison to both V1182 and legacy V839. No FPS claim from counts alone.
