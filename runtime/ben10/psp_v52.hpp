#pragma once
#include <3ds.h>
#include <atomic>
namespace psp::v52 {
struct Split {
    Thread thread{};
    LightEvent work{},finished{};
    std::atomic<int> state{};
    bool (*invoke)(void*){};
    void* context{};
    bool result{},enabled{};
    unsigned jobs{},vertices{},slow{};
    static void entry(void* ptr){
        auto& q=*static_cast<Split*>(ptr);
        for(;;){
            LightEvent_Wait(&q.work);
            if(q.state.load(std::memory_order_acquire)==2)return;
            q.result=q.invoke(q.context);
            q.state.store(0,std::memory_order_release);
            LightEvent_Signal(&q.finished);
        }
    }
    void start(){
        LightEvent_Init(&work,RESET_ONESHOT);
        LightEvent_Init(&finished,RESET_ONESHOT);
        thread=threadCreate(entry,this,65536,0x30,2,false);
        enabled=thread!=nullptr;
    }
    void close(){
        if(!thread)return;
        enabled=false;state.store(2);LightEvent_Signal(&work);
        threadJoin(thread,U64_MAX);threadFree(thread);thread=nullptr;
    }
    template<class Fn> bool run(unsigned n,Fn fn){
        if(!enabled||n<256)return fn(0,n);
        const auto mid=n/2;
        auto right=[&](){return fn(mid,n-mid);};
        context=&right;
        invoke=[](void* p){return (*static_cast<decltype(right)*>(p))();};
        state.store(1,std::memory_order_release);
        const auto begin=svcGetSystemTick();
        LightEvent_Signal(&work);
        const bool left=fn(0,mid);
        const auto half=svcGetSystemTick();
        do{LightEvent_Wait(&finished);}while(state.load(std::memory_order_acquire)!=0);
        ++jobs;vertices+=n;
        if(svcGetSystemTick()-half>half-begin && ++slow>=4)enabled=false;
        return left&&result;
    }
};
inline Split split;
struct Lifetime {~Lifetime(){split.close();}};
}
