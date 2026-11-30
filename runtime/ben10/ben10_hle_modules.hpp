#pragma once

namespace psprecomp { class Runtime; }
namespace p3p3ds { class KernelState; }

namespace ben10 {

// Registers only the reusable, game-independent PSP HLE modules from the
// pinned P3P3DS MIT submodule. P3P-specific one-off NID overrides are excluded.
// Every matching NID still requires per-title ABI/behaviour validation.
void register_psp_hle_modules(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel);

} // namespace ben10
