# Closed original handler CFG analysis (V1199)
Extends the conservative original handler inventory beyond single closed
basic blocks to bounded acyclic scalar/memory-only control graphs. Rejects
unrecognized helpers, external calls, non-scalar state, indirect dispatch,
cycles, nonuniform exits and unsupported fetch paths. Only paths exiting
the original VM fetch at one proven width are eligible. Source/actual
successor/architectural tests are still mandatory. No original bodies
or protected assets are embedded in this reusable source.
