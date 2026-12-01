#include "psp_ge_performance.hpp"
#include <cassert>

int main() {
    ben10::PspGePerformanceGovernor governor;
    assert(ben10::PspGePerformanceGovernor::target_fps == 30.0);
    assert(!governor.performance_mode());

    // A single slow window must not cause a visual-quality change.
    for (int i = 0; i < 30; ++i) governor.record_frame_interval(40.0);
    assert(governor.performance_mode() == false);
    for (int i = 0; i < 30; ++i) governor.record_frame_interval(40.0);
    assert(governor.performance_mode());
    assert(governor.estimated_fps() > 24.9 && governor.estimated_fps() < 25.1);

    // Recovery is deliberately slower than degradation to avoid oscillation.
    for (int i = 0; i < 4 * 30; ++i) governor.record_frame_interval(16.7);
    assert(governor.performance_mode());
    for (int i = 0; i < 30; ++i) governor.record_frame_interval(16.7);
    assert(!governor.performance_mode());

    // Invalid intervals do not pollute the estimator.
    const auto measured = governor.measured_frames();
    governor.record_frame_interval(0.0);
    governor.record_frame_interval(-1.0);
    governor.record_frame_interval(2000.0);
    assert(governor.measured_frames() == measured);
    return 0;
}
