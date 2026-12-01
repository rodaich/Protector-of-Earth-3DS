#pragma once
#include <cstdint>

namespace ben10 {

// 30 FPS is the minimum target. The governor never removes game geometry,
// disables depth/alpha correctness, or changes simulation timing. It first
// falls back to nearest texture filtering when sustained frame intervals
// exceed budget, and only restores linear filtering after sustained headroom.
class PspGePerformanceGovernor {
public:
    static constexpr double target_fps = 30.0;
    static constexpr double frame_budget_ms = 1000.0 / target_fps;
    static constexpr double recovery_budget_ms = 28.0;
    static constexpr std::uint32_t sample_window = 30;

    void reset() noexcept {
        samples_ = 0;
        window_total_ms_ = 0.0;
        last_frame_ms_ = 0.0;
        estimated_fps_ = 0.0;
        slow_windows_ = 0;
        fast_windows_ = 0;
        performance_mode_ = false;
        measured_frames_ = 0;
    }

    // Supply elapsed wall-clock milliseconds between game VBlank callbacks.
    // This is a cadence measurement, not a GPU timestamp; it includes missed
    // VBlanks and is intentionally conservative.
    void record_frame_interval(double elapsed_ms) noexcept {
        if (!(elapsed_ms > 0.0) || elapsed_ms > 1000.0) return;
        last_frame_ms_ = elapsed_ms;
        ++measured_frames_;
        window_total_ms_ += elapsed_ms;
        if (++samples_ < sample_window) return;

        const double average = window_total_ms_ / static_cast<double>(samples_);
        estimated_fps_ = average > 0.0 ? 1000.0 / average : 0.0;
        if (average > frame_budget_ms) {
            ++slow_windows_;
            fast_windows_ = 0;
            if (slow_windows_ >= 2) performance_mode_ = true;
        } else if (average < recovery_budget_ms) {
            ++fast_windows_;
            slow_windows_ = 0;
            if (fast_windows_ >= 5) performance_mode_ = false;
        } else {
            slow_windows_ = 0;
            fast_windows_ = 0;
        }
        samples_ = 0;
        window_total_ms_ = 0.0;
    }

    bool performance_mode() const noexcept { return performance_mode_; }
    double estimated_fps() const noexcept { return estimated_fps_; }
    double last_frame_ms() const noexcept { return last_frame_ms_; }
    std::uint64_t measured_frames() const noexcept { return measured_frames_; }
    std::uint32_t samples_in_window() const noexcept { return samples_; }

private:
    std::uint32_t samples_{};
    double window_total_ms_{};
    double last_frame_ms_{};
    double estimated_fps_{};
    std::uint32_t slow_windows_{};
    std::uint32_t fast_windows_{};
    bool performance_mode_{};
    std::uint64_t measured_frames_{};
};

} // namespace ben10
