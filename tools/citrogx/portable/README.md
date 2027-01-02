# CitroGX integration into the portable Windows builder (research source)

Use the existing V1021.1 builder source directory, not the source tree containing a commercial ISO. Run `python install_experimental.py <original-source> <new-experimental-source>` from the parent directory of modules CGX01...07. It copies source to a fresh independent directory and patches only that copy with exact anchors; the original remains unchanged. No Docker/WSL/reinstall added. Existing portable bundled Python/devkitPro/MSYS2 is used. CLI `--citrogx-experimental` links CGX01/02/03, and optional `--citrogx-differential` selects CGX04 instead of CGX03; pinned SDK required for internal context wrappers. All runtime flags default off and existing game assets, native resolution, audio/HUD and CIA heap fix remain under the original builder/runtime. This is not a promoted Windows release or claim of 30/60 FPS. Actual gameplay A/P and clean hardware/equivalent tests are required before distributing an enabled mode by default. A/B flags are documented in the individual modules. No proprietary game data or AOT shipped.

## Independent CGX05–07 options (research only)

The installer now applies source modules CGX01–07 to a fresh source copy.
All new CMake defaults are OFF. Optional builder CLI switches:
- `--citrogx-budget`: compile CGX05 diagnostic; the `cgx05-frame-budget.flag`
  must exist on SD to produce GPU submission timing histograms.
- `--citrogx-normal`: select CGX06 exact V511 lighting-only normal deferral.
- `--citrogx-specular`: select CGX07 zero specular contribution branch;
  requires `--citrogx-normal`.

These options are independent of the optional command-packet modes. They
use separate build cache/output variants; old builder source and normal
default profile are unchanged. CGX06/07 actual shaders preserve the original
uniform ABI. The installer ran on the actual V1021.1 source-only update and
all exact anchors succeeded. With the base builder's generic import modules
restored, actual CLI --help and invalid dependency rejection succeeded.
A full Windows build and runtime/hardware speed validation of these new
opt-in profiles have not yet been completed. Do not select them by default.
