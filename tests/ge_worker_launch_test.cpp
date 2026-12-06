// Host test (std::thread stands in for the 3DS thread API).
#include "../platform/3ds-ben10/ge_worker_launch.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
using namespace ben10;
static std::atomic<int> g_entry_runs{0};
static void entry(void *) { g_entry_runs.fetch_add(1); }
struct Fake {
    enum Mode { Immediate, NeverRuns, CreateFails } mode;
    explicit Fake(Mode m) : mode(m) {}
    void (*saved_fn)(void *) = nullptr; void *saved_arg = nullptr;
    std::thread th;
    bool create(void (*fn)(void *), void *arg, void *&handle) {
        if (mode == CreateFails) return false;
        saved_fn = fn; saved_arg = arg;
        handle = reinterpret_cast<void *>(std::uintptr_t{1});
        if (mode == Immediate) th = std::thread([fn, arg] { fn(arg); });
        return true;
    }
    std::uint64_t now_ms() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void sleep_ms(unsigned ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
};
int main() {
    void *h;
    {
        GeWorkerLaunch l; l.entry = entry; Fake f(Fake::Immediate);
        assert(start_ge_worker(f, &l, h, 500) == GeWorkerStart::Running);
        f.th.join(); assert(g_entry_runs.load() == 1);
    }
    {
        GeWorkerLaunch l; l.entry = entry; Fake f(Fake::CreateFails);
        assert(start_ge_worker(f, &l, h, 500) == GeWorkerStart::CreateFailed);
        assert(h == nullptr);
    }
    {
        GeWorkerLaunch l; l.entry = entry; Fake f(Fake::NeverRuns);
        const auto t0 = f.now_ms();
        assert(start_ge_worker(f, &l, h, 100) == GeWorkerStart::NeverScheduled);
        const auto dt = f.now_ms() - t0; assert(dt >= 90 && dt < 1000);
        assert(l.state.load() == GeWorkerLaunch::kAbandoned);
        const int before = g_entry_runs.load();
        f.saved_fn(f.saved_arg);
        assert(g_entry_runs.load() == before);
    }
    std::puts("ge_worker_launch host test: PASS");
    return 0;
}
