#include "psp_runtime_extensions.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>

namespace ben10::runtime {
std::size_t ImportKeyHash::operator()(const ImportKey &k) const noexcept {
    const auto a=std::hash<std::string>{}(k.library), b=std::hash<std::uint32_t>{}(k.nid);
    return a ^ (b+0x9e3779b9u+(a<<6u)+(a>>2u));
}
bool ImportResolver::register_handler(const ImportKey &k,HleHandler fn,void *u) {
    if(k.library.empty()||!k.nid||!fn||handlers_.count(k)) return false;
    handlers_.emplace(k,Handler{fn,u}); return true;
}
bool ImportResolver::bind_syscall(std::uint32_t c,const ImportKey &k) {
    if(c>0xFFFFFu||syscall_to_key_.count(c)||!handlers_.count(k)) return false;
    syscall_to_key_.emplace(c,k); return true;
}
bool ImportResolver::dispatch(allegrex::Cpu &cpu,std::uint32_t code) const {
    auto b=syscall_to_key_.find(code); if(b==syscall_to_key_.end()) return false;
    auto h=handlers_.find(b->second); if(h==handlers_.end()) return false;
    std::array<std::uint32_t,8> args{};
    for(std::size_t i=0;i<8;++i) args[i]=cpu.gpr[4+i];
    std::uint32_t result=0;
    if(!h->second.fn(h->second.user,cpu,args,result)) return false;
    cpu.gpr[2]=result; cpu.gpr[0]=0; return true;
}
bool ImportResolver::machine_dispatch(void *u,allegrex::Cpu *c,std::uint32_t code) {
    return u&&c&&static_cast<ImportResolver *>(u)->dispatch(*c,code);
}
void ImportResolver::attach(allegrex::PspMachine &m) { m.set_syscall_handler(&machine_dispatch,this); }

std::uint32_t ThreadScheduler::create(std::uint32_t e,std::uint32_t gp,std::uint32_t sp,std::int32_t p) {
    if(!e||(e&3u)||!sp||(sp&7u)||p<0||p>127) return 0;
    auto id=next_id_++; threads_.push_back(Thread{id,e,gp,sp,0,p,State::Created}); return id;
}
const ThreadScheduler::Thread *ThreadScheduler::find(std::uint32_t id) const {
    auto i=std::find_if(threads_.begin(),threads_.end(),[&](const Thread &t){return t.id==id;});
    return i==threads_.end()?nullptr:&*i;
}
bool ThreadScheduler::start(std::uint32_t id) {
    auto i=std::find_if(threads_.begin(),threads_.end(),[&](const Thread&t){return t.id==id;});
    if(i==threads_.end()||i->state!=State::Created)return false;i->state=State::Ready;return true;
}
bool ThreadScheduler::exit(std::uint32_t id) {
    auto i=std::find_if(threads_.begin(),threads_.end(),[&](const Thread&t){return t.id==id;});
    if(i==threads_.end()||i->state==State::Dead)return false;i->state=State::Dead;if(current_==id)current_=0;return true;
}
bool ThreadScheduler::suspend(std::uint32_t id) {
    auto i=std::find_if(threads_.begin(),threads_.end(),[&](const Thread&t){return t.id==id;});
    if(i==threads_.end()||(i->state!=State::Ready&&i->state!=State::Running))return false;
    i->state=State::Suspended;if(current_==id)current_=0;return true;
}
bool ThreadScheduler::resume(std::uint32_t id) {
    auto i=std::find_if(threads_.begin(),threads_.end(),[&](const Thread&t){return t.id==id;});
    if(i==threads_.end()||i->state!=State::Suspended)return false;i->state=State::Ready;return true;
}
bool ThreadScheduler::sleep(std::uint32_t id,std::uint32_t ticks) {
    auto i=std::find_if(threads_.begin(),threads_.end(),[&](const Thread&t){return t.id==id;});
    if(i==threads_.end()||(i->state!=State::Ready&&i->state!=State::Running))return false;
    i->wake_tick=clock_+std::max(1u,ticks);i->state=State::Sleeping;if(current_==id)current_=0;return true;
}
void ThreadScheduler::tick(std::uint32_t n) {
    clock_+=n;for(auto&t:threads_)if(t.state==State::Sleeping&&static_cast<std::int32_t>(clock_-t.wake_tick)>=0)t.state=State::Ready;
}
std::uint32_t ThreadScheduler::schedule() {
    std::vector<Thread*> ready;for(auto&t:threads_)if(t.state==State::Ready||t.state==State::Running)ready.push_back(&t);
    if(ready.empty()){current_=0;return 0;}
    auto p=(*std::min_element(ready.begin(),ready.end(),[](auto*a,auto*b){return a->priority<b->priority;}))->priority;
    std::vector<Thread*> same;for(auto*t:ready)if(t->priority==p)same.push_back(t);
    std::sort(same.begin(),same.end(),[](auto*a,auto*b){return a->id<b->id;});
    auto chosen=same[rotation_++%same.size()];for(auto*t:ready)t->state=State::Ready;
    chosen->state=State::Running;current_=chosen->id;return current_;
}

float Vfpu::get(std::size_t i) const {return i<128?registers_[i]:0.0f;}
bool Vfpu::set(std::size_t i,float v){if(i>=128||!std::isfinite(v))return false;registers_[i]=v;return true;}
bool Vfpu::add(std::size_t d,std::size_t a,std::size_t b,std::size_t n){
    if(n<1||n>4||d+n>128||a+n>128||b+n>128)return false;float t[4]{};
    for(std::size_t i=0;i<n;++i)t[i]=registers_[a+i]+registers_[b+i];
    for(std::size_t i=0;i<n;++i)registers_[d+i]=t[i];return true;
}
bool Vfpu::multiply(std::size_t d,std::size_t a,std::size_t b,std::size_t n){
    if(n<1||n>4||d+n>128||a+n>128||b+n>128)return false;float t[4]{};
    for(std::size_t i=0;i<n;++i)t[i]=registers_[a+i]*registers_[b+i];
    for(std::size_t i=0;i<n;++i)registers_[d+i]=t[i];return true;
}
bool Vfpu::scale(std::size_t d,std::size_t s,float x,std::size_t n){
    if(n<1||n>4||d+n>128||s+n>128||!std::isfinite(x))return false;float t[4]{};
    for(std::size_t i=0;i<n;++i)t[i]=registers_[s+i]*x;
    for(std::size_t i=0;i<n;++i)registers_[d+i]=t[i];return true;
}
bool Vfpu::dot(float &out,std::size_t a,std::size_t b,std::size_t n) const {
    if(n<1||n>4||a+n>128||b+n>128)return false;float v=0;for(std::size_t i=0;i<n;++i)v+=registers_[a+i]*registers_[b+i];out=v;return true;
}
void Vfpu::reset() noexcept {registers_.fill(0.0f);}

bool GeRendererBridge::submit(Primitive p,const Vertex *v,std::size_t n) {
    if(!v||!n)return false;
    switch(p){
    case Primitive::Points:break;
    case Primitive::Lines:if(n%2)return false;break;
    case Primitive::Triangles:if(n%3)return false;break;
    case Primitive::LineStrip:if(n<2)return false;break;
    case Primitive::TriangleStrip:case Primitive::TriangleFan:if(n<3)return false;break;
    }
    for(std::size_t i=0;i<n;++i)if(!std::isfinite(v[i].x)||!std::isfinite(v[i].y)||!std::isfinite(v[i].z)||!std::isfinite(v[i].u)||!std::isfinite(v[i].v))return false;
    Batch b;b.primitive=p;b.vertices.assign(v,v+n);batches_.push_back(std::move(b));return true;
}
bool GeRendererBridge::map_psp_viewport(const Vertex &in,Vertex &out,float pw,float ph,float tw,float th) {
    if(!std::isfinite(pw)||!std::isfinite(ph)||!std::isfinite(tw)||!std::isfinite(th)||pw<=0||ph<=0||tw<=0||th<=0||!std::isfinite(in.x)||!std::isfinite(in.y))return false;
    out=in;out.x=in.x/pw*tw;out.y=in.y/ph*th;return true;
}
} // namespace ben10::runtime
