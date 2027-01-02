# CGX06: defer lighting-only PICA200 vertex calculations

CitroGX uses per-material, native vertex programs and a small matrix palette; see
[CitroGX native architecture](https://github.com/EstebanPdN/CitroGX/blob/7fe604e20014d342bad83ae118968ac162aaa2c0/docs/book/11-architecture.md)
and [software GPU](https://github.com/EstebanPdN/CitroGX/blob/7fe604e20014d342bad83ae118968ac162aaa2c0/docs/book/20-software-pica.md).
The current PSP-to-PICA renderer has a general V511 vertex shader. It initializes
the normal for all vertices, then also transforms the normal by the blended
skin matrix even when lighting is disabled. In the audited original heavy replay,
232,814 model-start batches were unlit; the existing world uniform counters
recorded 346,380 updates/hits in total. Those counts motivate a test, not a GPU
utilization or FPS measurement.

This shader-only candidate leaves the entire position blend, world and
projection, UV transform, vertex color and lighting arithmetic unchanged.
Instead, it defers the original normal initialization and skinned normal
transform to the existing lighting-only call. To keep the exact original
blended matrix rows alive (r10/r11/r12), move the independent UV output after
lighting/color. The norm's W is already zero; the redundant second move is
removed. There is no extra conditional branch in unlit code. Lit code checks
the existing skin bool before the original normal dot products. No new
uniform, shader program switch, texture format, memory pool, draw order,
resolution, interpolation, or geometry change.

Guarded source transform is pinned to the exact original V511 shader SHA256
0df7a22ce5c144b78d418899ee02ef29eaa2fd9f25a32ec3ac69022a1c124c92.
Generated variant SHA256 c45a9751e8375e9a6e87c9a3cca25ba31a49742ffba2c22840801d6d99016faf.
Both actual picasso shaders assembled successfully; original/candidate SHBIN
40767888206b49197be6e23e2ebda9f36b6f3c6133774e30a796ca4fa287a109 and
f4257de522372f942585c9cdf41e4a0fbf7b9846095d9ba88bd5b25c49813e0a.
Host PICA test harness uses the actual assembled shaders and all 512 boolean
combinations; no original game data is in the test. Run the host comparison
only when no clean emulator performance measurement is active. Host model is
not proof of physical console rasterization or performance.
CMake PSP_CGX06 is OFF by default and fails on incompatible renderer families.
After host test, actual ARM11 build and original full replay must match all
20 image hashes, original PCM, GE, cache/APZ, HUD; then measure separate
same-route clean controls and candidate with repeats. No claim of improved FPS
yet. Revert simply by building with PSP_CGX06=OFF.

Source-only transform and tests, no ROM, audio or derived game resources.

**Host model verified 2027-01-02:** all 10,240 actual assembled-shader
comparisons passed byte-for-byte (output vertex slots), no unsupported
instructions, identical uniform layout across the two SHBINs.

| Skin | Light | Exact comparisons | Original instructions | Candidate |
|---|---|---:|---:|---:|
| no | no | 2,560 | 70,400 | 65,280 |
| no | yes | 2,560 | 408,320 | 410,880 |
| yes | no | 2,560 | 180,480 | 162,560 |
| yes | yes | 2,560 | 518,400 | 518,400 |

In the software PICA model the unlit rigid path saves two instructions per
vertex and the unlit skinned path saves seven; lit rigid adds one, and lit
skinned is unchanged. These are exact interpreter instruction counts, not
hardware timing. Actual 14,400-VBlank original replay passed all exact top and bottom image, original PCM, GE, cache/APZ and HUD checks. Clean FPS comparison pending.
