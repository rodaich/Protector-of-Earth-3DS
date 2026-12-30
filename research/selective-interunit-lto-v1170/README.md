# V1170: selective inter-unit native LTO (diagnostic proposal)

The existing runtime link supports LTO, while generated AOT source files
usually disable it. Select six measured hot native units, preserving strict
floating point and the original code/dispatch, and allow the linker to
optimize across those units and runtime helpers. This is comparable to
the repository's earlier V324 experiment but uses the current transformed
original native source. It is not enabled in a release.

Test a same-source B profile before and after, preserve unrelated compile
commands, reject any LTO type mismatch or original replay discrepancy,
measure both isolated clocks, and record actual code size. Keep separate
from profile feedback and source-asset experiments.

The actual selected native link passed strict LTO type checks and original replay fidelity, but the isolated FPS was not better. Research only; no production flag enabled.
