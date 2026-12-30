# Experimental native graphics control-flow and code footprint (V1128)

This source-only research pass is for the owner-provided original PSP executable and the V1117 material / V1121 split-root compiler inputs in this branch. It does not contain generated game code, game assets, media, private reports, or release binaries. The stable Windows builder and CIA launch fix are unchanged.

* `rewrite_native_switch.py`: expand one isolated original graphics helper to cover two verified dynamic targets. Read the live branch destination and preserve the original dispatcher for any other value. Original local-transfer budget and delayed-slot operations stay intact. The generated original body is never committed.
* `patch_root_audit.py`: keep the root architecture verification alive when returning to the existing local dispatcher, rather than dropping the pending sample; count actual continuation and exit destinations.
* `psp_native_switch_v1128.hpp`: audit the two native target lanes, disabled in fast mode.
* `outline_cold_quad.py` and `psp_quad_cold_v1125.hpp`: share identical cold VFPU quad fallback code across eligible AOT units, retaining exact original ordered loads/stores and fast path. Reject unrecognized address expressions. The pass verifies its exact inverse and writes separate output files.
* `test_cold_quad.cpp`: 60,000 randomized exact original-style VFPU quad load/store pairs with actual AllegrexContext, matching physical lanes, memory, and access order.

## Reproduction
Run the switch rewrite against the same owner-local material-annotated original unit31 used by V1121. Apply the audit patch to the generated unit and V1121 root audit header, include the counter header from the main launcher, write the counters at shutdown, and link the original runtime. If testing footprint, run the cold outline pass against the generated unit directory; copy only the generated outputs into the private build tree and include the generic cold helper. Retain all baseline originals for a reversible comparison. New candidates remain opt-in. Integration must be done by the authorized owner's original ISO builder; no game data is provided here.

## Observed validation (Azahar only)
The owner-local ARM11 build V1128 completed the original 14,400-VBlank replay. All 565,563 root returns and all 4,419 sampled complete architectural/stack states matched, and 668,121 computed branches executed in the expanded native helper with no dispatcher fallback or exit in this route. Original frame images (top and lower HUD), graphics work, PCM audio and resource cache accounting matched. The separate V1126 cold pass linked successfully and reduced native executable text by 374,880 bytes in its same-source comparison; original full replay also matched. These are fidelity/code-footprint findings, **not** a physical-New3DS or FPS result. Clean isolated performance and later-route/hardware validation are pending.
