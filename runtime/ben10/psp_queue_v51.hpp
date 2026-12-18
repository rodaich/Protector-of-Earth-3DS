#pragma once
#include <atomic>
#include <memory>
#include <array>
namespace p3p3ds::n3ds {
// Single producer inside GeManager::pump. SyncOnExit protects guest source
// bytes until the last queued draw has completed and close_run has returned.
class Queue51 final : public ge::GeRenderer {
    struct Item {
        ge::GeRegisters regs{};
        psprecomp::GuestMemory* mem{};
        ge::Prim prim{};
        unsigned count{},vertex{},index{};
    };
    std::array<Item,64> ring{};
    std::unique_ptr<GpuRenderer> gpu;
    std::atomic<unsigned> published{},done{};
    std::atomic<bool> stop{},ready{};
    Thread thread{};
    LightEvent work{},space{};
    unsigned tail{};
    static void run(void* ptr){
        auto& q=*static_cast<Queue51*>(ptr);
        unsigned head=0;
        q.ready.store(true);
        for(;;){
            auto end=q.published.load(std::memory_order_acquire);
            if(end==head){
                if(q.stop.load())return;
                LightEvent_Wait(&q.work);
                continue;
            }
            while(head!=end){
                auto& x=q.ring[head&63];
                q.gpu->draw(*x.mem,x.regs,x.prim,x.count,x.vertex,x.index);
                ++head;
            }
            q.done.store(head,std::memory_order_release);
            LightEvent_Signal(&q.space);
        }
    }
    void publish(){
        if(published.load(std::memory_order_relaxed)==tail)return;
        published.store(tail,std::memory_order_release);
        LightEvent_Signal(&work);
    }
    void wait(){
        publish();
        while(done.load(std::memory_order_acquire)!=tail)LightEvent_Wait(&space);
    }
public:
    explicit Queue51(std::unique_ptr<GpuRenderer> g):gpu(std::move(g)){
        LightEvent_Init(&work,RESET_ONESHOT);
        LightEvent_Init(&space,RESET_ONESHOT);
        thread=threadCreate(run,this,128*1024,0x30,2,false);
        for(int i=0;thread && i<250 && !ready.load();++i)svcSleepThread(1000000);
        active=thread && ready.load();
    }
    bool active{};
    unsigned queued{},full{};
    ~Queue51() override {
        if(thread){
            wait();stop.store(true);LightEvent_Signal(&work);
            threadJoin(thread,U64_MAX);threadFree(thread);
        }
    }
    void draw(psprecomp::GuestMemory& m,const ge::GeRegisters& r,ge::Prim p,
              std::uint32_t n,std::uint32_t v,std::uint32_t i) override {
        if(!active){gpu->draw(m,r,p,n,v,i);return;}
        if(tail-done.load(std::memory_order_acquire)>=64){
            ++full;publish();
            while(tail-done.load(std::memory_order_acquire)>=64)LightEvent_Wait(&space);
        }
        auto& x=ring[tail&63];
        x.regs=r;x.mem=&m;x.prim=p;x.count=n;x.vertex=v;x.index=i;
        ++tail;++queued;
        if(tail-published.load(std::memory_order_relaxed)>=16)publish();
    }
    void sync() override {wait();gpu->sync();}
    void drain() override {sync();gpu->drain();}
    void transfer(psprecomp::GuestMemory& m,const ge::GeRegisters& r) override {
        sync();gpu->transfer(m,r);
    }
    const ge::DrawStats& stats() const override {
        const_cast<Queue51*>(this)->wait();return gpu->stats();
    }
};
}
