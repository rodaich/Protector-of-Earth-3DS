#pragma once
#include <atomic>
#include <cstdint>
namespace ben10 {
struct GeWorkerLaunch {
    static constexpr int kPending = 0;
    static constexpr int kRunning = 1;
    static constexpr int kAbandoned = 2;
    void (*entry)(void *) = nullptr;
    void (*on_started)() = nullptr;
    void *arg = nullptr;
    std::atomic<int> state{kPending};
};
inline void ge_worker_trampoline(void *p) {
    auto *launch = static_cast<GeWorkerLaunch *>(p);
    int expected = GeWorkerLaunch::kPending;
    if (!launch->state.compare_exchange_strong(expected, GeWorkerLaunch::kRunning))
        return;
    if (launch->on_started) launch->on_started();
    launch->entry(launch->arg);
}
enum class GeWorkerStart { Running, CreateFailed, NeverScheduled };
template <class Platform>
GeWorkerStart start_ge_worker(Platform &platform, GeWorkerLaunch *launch,
                              void *&handle, unsigned timeout_ms) {
    handle = nullptr;
    if (!platform.create(&ge_worker_trampoline, launch, handle))
        return GeWorkerStart::CreateFailed;
    const std::uint64_t started = platform.now_ms();
    while (launch->state.load() == GeWorkerLaunch::kPending) {
        if (platform.now_ms() - started >= timeout_ms) break;
        platform.sleep_ms(1u);
    }
    int expected = GeWorkerLaunch::kPending;
    if (launch->state.compare_exchange_strong(expected, GeWorkerLaunch::kAbandoned))
        return GeWorkerStart::NeverScheduled;
    return GeWorkerStart::Running;
}
} // namespace ben10
