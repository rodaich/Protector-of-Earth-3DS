#include "psp_ge_performance.hpp"
#include <cassert>
int main() {
    ben10::PspGePerformanceGovernor governor;
    assert(ben10::PspGePerformanceGovernor::target_fps==60.0);
    assert(ben10::PspGePerformanceGovernor::minimum_fps==30.0);
    assert(!governor.performance_mode() && !governor.below_minimum());
    for(int i=0;i<30;++i) governor.record_frame_interval(20.0);
    assert(!governor.performance_mode());
    for(int i=0;i<30;++i) governor.record_frame_interval(20.0);
    assert(governor.performance_mode() && !governor.below_minimum());
    assert(governor.estimated_fps()>49.9 && governor.estimated_fps()<50.1);
    for(int i=0;i<30;++i) governor.record_frame_interval(40.0);
    assert(!governor.below_minimum());
    for(int i=0;i<30;++i) governor.record_frame_interval(40.0);
    assert(governor.below_minimum());
    assert(governor.estimated_fps()>24.9 && governor.estimated_fps()<25.1);
    for(int i=0;i<4*30;++i) governor.record_frame_interval(15.0);
    assert(governor.performance_mode());
    for(int i=0;i<30;++i) governor.record_frame_interval(15.0);
    assert(!governor.performance_mode() && !governor.below_minimum());
    const auto measured=governor.measured_frames();
    governor.record_frame_interval(0.0); governor.record_frame_interval(-1.0);
    governor.record_frame_interval(2000.0);
    assert(governor.measured_frames()==measured);
    return 0;
}
