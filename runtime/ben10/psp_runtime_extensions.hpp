#pragma once
#include "psp_machine.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace ben10::runtime {
struct ImportKey {
    std::string library;
    std::uint32_t nid = 0;
    bool operator==(const ImportKey &o) const noexcept { return library == o.library && nid == o.nid; }
};
struct ImportKeyHash { std::size_t operator()(const ImportKey &k) const noexcept; };
using HleHandler = bool (*)(void *, allegrex::Cpu &, const std::array<std::uint32_t,8> &, std::uint32_t &);

class ImportResolver {
public:
    bool register_handler(const ImportKey &, HleHandler, void *user=nullptr);
    bool bind_syscall(std::uint32_t, const ImportKey &);
    bool dispatch(allegrex::Cpu &, std::uint32_t) const;
    static bool machine_dispatch(void *, allegrex::Cpu *, std::uint32_t);
    void attach(allegrex::PspMachine &);
private:
    struct Handler { HleHandler fn; void *user; };
    std::unordered_map<ImportKey,Handler,ImportKeyHash> handlers_;
    std::unordered_map<std::uint32_t,ImportKey> syscall_to_key_;
};

class ThreadScheduler {
public:
    enum class State : std::uint8_t { Created, Ready, Running, Sleeping, Suspended, Dead };
    struct Thread { std::uint32_t id=0,entry=0,gp=0,sp=0,wake_tick=0; std::int32_t priority=32; State state=State::Created; };
    std::uint32_t create(std::uint32_t,std::uint32_t,std::uint32_t,std::int32_t);
    bool start(std::uint32_t); bool exit(std::uint32_t); bool suspend(std::uint32_t);
    bool resume(std::uint32_t); bool sleep(std::uint32_t,std::uint32_t);
    void tick(std::uint32_t=1); std::uint32_t schedule();
    const Thread *find(std::uint32_t) const;
    std::uint32_t current() const noexcept { return current_; }
private:
    std::vector<Thread> threads_;
    std::uint32_t next_id_=1,current_=0,clock_=0,rotation_=0;
};

class Vfpu {
public:
    static constexpr std::size_t kRegisterCount=128;
    float get(std::size_t) const;
    bool set(std::size_t,float);
    bool add(std::size_t,std::size_t,std::size_t,std::size_t);
    bool multiply(std::size_t,std::size_t,std::size_t,std::size_t);
    bool scale(std::size_t,std::size_t,float,std::size_t);
    bool dot(float &,std::size_t,std::size_t,std::size_t) const;
    void reset() noexcept;
private:
    std::array<float,kRegisterCount> registers_{};
};

class GeRendererBridge {
public:
    enum class Primitive : std::uint8_t { Points,Lines,LineStrip,Triangles,TriangleStrip,TriangleFan };
    struct Vertex { float x=0,y=0,z=0,u=0,v=0; std::uint32_t rgba=0xFFFFFFFFu; };
    struct Batch { Primitive primitive=Primitive::Triangles; std::vector<Vertex> vertices; };
    bool submit(Primitive,const Vertex *,std::size_t);
    const std::vector<Batch> &batches() const noexcept { return batches_; }
    void clear() noexcept { batches_.clear(); }
    static bool map_psp_viewport(const Vertex &,Vertex &,float=480.0f,float=272.0f,float=400.0f,float=240.0f);
private:
    std::vector<Batch> batches_;
};
} // namespace ben10::runtime
