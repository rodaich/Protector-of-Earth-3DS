# Optional native-script builder overlay (V1220)
Candidate source-only builder integration. The owner supplies a private
word-free recipe alongside the original PSP ISO. Extract and verify
original loose resources as usual, regenerate structural record bounds,
rebuild the exact original native plan, emit compact private map and
identity headers, configure a separate ARM build and replace only
disposable generated AOT units. Main uses an optional CMake include/
definition; existing per-source compile flags, CIA startup fix and
stable default build remain unchanged. An explicit experimental enable
flag is added through the existing verified SD manifest; the default
runtime remains off.

Actual owner-local original recipe preparation produced 15 overlay
outputs, regenerated 362 shared native nodes and all 4,164 source
offsets. Tested idempotent application, partial CMake regeneration
repair, verified cache reuse, actual separate CMake configure and
generated unit patch; all three actual main/VM/decoder ARM C++ syntax
checks passed on the separate CIA-fixed development source. This is
not a verified full Windows package or a physical FPS improvement.
Do not publish private recipes, source maps or generated original code.

A simulated Windows CRLF generated-source case also passed authenticated
canonical-text identity and idempotent patching. Raw file hashes still
protect transaction/cache files; only the original generated-source
identity uses universal-newline canonicalization so relocating the portable
build or Windows line endings cannot silently alter original instructions.

The optional CLI/CMake hooks were also applied to the exact retrieved
source-only V1021.1 portable update (not a guessed frontend), and its
Python builder syntax passed. V1221 adds an explicit experimental
profile and packaged-private-recipe option, leaving V828 as the default.
Actual Windows UI smoke is separate from native ISO compilation and
hardware performance.
