# Native graphics AOT research (V1117–V1121)

This **opt-in experimental source branch** isolates hot original graphics
routines in the PSP-to-ARM11 recompilation pipeline. It does not replace the
game's gameplay, assets, resolution, audio, HUD, or the stable portable builder.

- **V1117**: checked live 52-byte material-record spans. Each read still uses
  the current owner-local guest RAM. Invalid ranges use the original accessor.
- **V1118**: two hot local graphics routines split into native functions.
  Original external calls, local transfer budget, and cold dispatch remain.
- **V1121**: experimental extension to an 11-function local call DAG.
  It is being evaluated separately.
- The V1117 and V1118 semantic A/P replay checks passed locally with the
  original application. A clean performance improvement is not yet claimed.
  These switches are not enabled by default.

## Owner-local development use

Supply your legally obtained original game to the existing builder. Generate
the existing V408-style AOT unit31 locally. The script below rewrites that
private generated file into a **new** output file and makes the associated
runtime flags available. It deliberately refuses incompatible source shapes.

```sh
python apply_owner_local.py --source-root /path/to/local/source \
  --input-unit /path/to/generated_unit_0031.cpp \
  --output-unit /path/to/experimental/generated_unit_0031.cpp \
  --variant clone
```

Use the generated output in place of the original unit31 for a separate
experimental build. Do not replace the stable production profile. Flags are
under the existing SD report directory:

- `v1117-material-span.flag`: A = exact read audit, P = live checked span.
- `v1118-local-clone.flag`: A = original boundary audit, P = native split with
  sampled audit, C = native split without audit instrumentation.
- `v1121-split-graphics-root.flag`: A = original root audit, P = native split
  with audit, C = native split without audit. Build with `--variant root`
  instead of clone.
- Absent flags select the original path.

Validate original input replay against the baseline, original top/bottom
frames, PCM, GE, HUD, return registers and stack before comparing clean
performance. Do not treat emulator cadence as physical New 3DS FPS.

No original executable, ISO, resources, audio, game-generated AOT source,
private state dumps, or precompiled game binaries are included.
