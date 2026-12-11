#pragma once
namespace p3p3ds { class KernelState; }
namespace ben10 {
// Uses the locally built LGPL libavcodec implementation; no media is bundled.
// Returns false if decoder allocation or initialization fails.
bool install_psp_avc_decoder(p3p3ds::KernelState &kernel);
}
