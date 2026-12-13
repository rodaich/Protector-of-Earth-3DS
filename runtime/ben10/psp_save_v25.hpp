#pragma once
#include <chrono>
#include <cstdint>
#include <algorithm>
namespace ben10::v25 {
struct SaveStats {
    std::uint64_t init{},polls{},updates{},waiting{},completed{},update_us{},max_update_us{},writes{},write_bytes{},write_us{};
    std::uint32_t mode{},result{};
};
inline SaveStats saves;
struct Timer {
    using Clock=std::chrono::steady_clock;
    Clock::time_point start=Clock::now();
    std::uint64_t &sum;
    std::uint64_t *maximum{};
    ~Timer() {
        auto us=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count());
        sum+=us;if(maximum)*maximum=std::max(*maximum,us);
    }
};
}
