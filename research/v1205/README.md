# Guarded original native calls (V1205)
Index the actual compiled Ninja sources, not an obsolete intermediate
directory. All 41,473 registered guest addresses have an exact
direct-entry mapping, verified against registration order, original
case label, unit range and merged wrapper remap. The owner-local
emitter selects only actual V1204 resolved call targets with verified
identities and sufficient measured exposure. Original live call operand,
guest PC, register-cache call wrapper, native runtime per-unit/depth
guards and return decision are retained. Other targets use the existing
indirect path. Compare sampled pre/post architectural state and every
original call return outcome, plus exact original replay, before clean
performance timing. Pending V1204 actual target evidence; no FPS claim.

Use the existing exact known-dynamic v729 path, retaining original dynamic
thread-generation, unit-registration and dispatch-work accounting rather
than substituting the constant-call runtime helper. The hottest validated
target is tested first (actual original B baseline 52,321 of 129,453
calls); all other selected targets use the guarded sparse switch.
