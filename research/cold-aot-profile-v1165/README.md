# V1165: profile-driven cold code size reduction

Source reference: https://github.com/endercodezz/P3P3DS/blob/master/docs/3DS_PLATFORM.md
(section 8.5). Persona 3 Portable uses compact cold units and fast measured hot
units; its authors verified code-size and host-runtime improvements. This is
not a guarantee of FPS on Ben 10 or a physical 3DS.

The current Ben 10 compilation uses -O3 on every unit. Preserve the existing
generated hot unit profile, the original extra production-specific hot list,
and any manually measured additional units; apply -Os only to other generated
units with strict floating-point behavior unchanged. In our current original
profile, unit 24 is a known important measured unit and should be kept hot.
Also retain units 50 and 0 conservatively until a fresh actual profile.
Compare compiler commands and ARM text size, exact original replay, and clean
FPS in an isolated pair. Do not release if performance regresses.

The compact build preserved all measured hot object bytes and reduced code size while the original replay passed correctness checks. The isolated FPS did not improve, so this remains an optional memory-focused research path, not the performance release.
