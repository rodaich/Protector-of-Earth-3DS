#pragma once
#include <cstdint>
namespace ben10 {
class PspGePerformanceGovernor {
public:
    static constexpr double target_fps = 60.0;
    static constexpr double minimum_fps = 30.0;
    static constexpr double frame_budget_ms = 1000.0 / target_fps;
    static constexpr double minimum_frame_budget_ms = 1000.0 / minimum_fps;
    static constexpr double recovery_budget_ms = 15.5;
    static constexpr double minimum_recovery_budget_ms = 32.0;
    static constexpr std::uint32_t sample_window = 30;
    void reset() noexcept {
        samples_=0; window_total_ms_=0.0; last_frame_ms_=0.0; estimated_fps_=0.0;
        slow_windows_=0; fast_windows_=0; below_minimum_windows_=0;
        performance_mode_=false; below_minimum_=false; measured_frames_=0;
    }
    void record_frame_interval(double elapsed_ms) noexcept {
        if (!(elapsed_ms>0.0) || elapsed_ms>1000.0) return;
        last_frame_ms_=elapsed_ms; ++measured_frames_; window_total_ms_+=elapsed_ms;
        if (++samples_<sample_window) return;
        const double average=window_total_ms_/static_cast<double>(samples_);
        estimated_fps_=average>0.0?1000.0/average:0.0;
        if (average>frame_budget_ms) {
            ++slow_windows_; fast_windows_=0;
            if (slow_windows_>=2) performance_mode_=true;
        } else if (average<recovery_budget_ms) {
            ++fast_windows_; slow_windows_=0;
            if (fast_windows_>=5) performance_mode_=false;
        } else { slow_windows_=0; fast_windows_=0; }
        if (average>minimum_frame_budget_ms) {
            ++below_minimum_windows_;
            if (below_minimum_windows_>=2) below_minimum_=true;
        } else if (average<minimum_recovery_budget_ms) {
            below_minimum_windows_=0; below_minimum_=false;
        } else { below_minimum_windows_=0; }
        samples_=0; window_total_ms_=0.0;
    }
    bool performance_mode() const noexcept { return performance_mode_; }
    bool below_minimum() const noexcept { return below_minimum_; }
    double estimated_fps() const noexcept { return estimated_fps_; }
    double last_frame_ms() const noexcept { return last_frame_ms_; }
    std::uint64_t measured_frames() const noexcept { return measured_frames_; }
    std::uint32_t samples_in_window() const noexcept { return samples_; }
private:
    std::uint32_t samples_{};
    double window_total_ms_{},last_frame_ms_{},estimated_fps_{};
    std::uint32_t slow_windows_{},fast_windows_{},below_minimum_windows_{};
    bool performance_mode_{},below_minimum_{};
    std::uint64_t measured_frames_{};
};
}
