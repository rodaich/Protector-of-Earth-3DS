#pragma once

namespace psprecomp { class Runtime; }
namespace p3p3ds { class KernelState; }

namespace ben10 {
void register_extra_psp_hle_services(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel);
}
