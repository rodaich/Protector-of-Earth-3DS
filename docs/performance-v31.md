# V31 — Direct GPU texture recovery
V30 matched interpreter QA produced 1,194 actual PICA200 presentations, 535 CPU
presentations and zero reference shadow raster time. The first battle was
visually observed; menu and save dialog had opaque white rectangles. Reference
renderer remained slower (battle candidate 0.622 presentations/s vs 1.533 for
direct GPU under interpreter), not a hardware benchmark. AOT/loose-resource QA
was still in flight when this revision was started.

V31 fixes an unconditional untextured draw on texture allocation failure:
after regular eviction and retry, submit and fence pending GPU work, clear
the decoded cache and retry once. If allocation still fails, retain background
instead of drawing a white rectangle. Track both recovery and irrecoverable
failures. Replace the overlapping packed XOR cache key with equality of the
full descriptor including CLUT mode and hash. Invalidate cached GPU state
at each command buffer boundary so bindings are explicitly restored.
Source is a generated copy of the pinned backend; V30 reference remains intact.

Log GPU stage timings, color-test and masked-alpha draw counts to distinguish
missing GE features from allocation issues. No claim that allocation is the
only cause of the menu artifacts. Full GPU/CPU EDRAM coherency and masked
color/alpha tests remain to be validated. The builder retains the loose
original-byte directory and does not claim arbitrary resource conversion.
