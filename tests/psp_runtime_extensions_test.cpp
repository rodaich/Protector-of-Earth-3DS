#include "psp_runtime_extensions.hpp"
#include <cassert>
#include <cmath>
using namespace ben10::runtime;
static bool add_handler(void*,ben10::allegrex::Cpu&,const std::array<std::uint32_t,8>&a,std::uint32_t&r){r=a[0]+a[1];return true;}
int main(){
 ImportResolver imports; ImportKey key{"ThreadManForUser",0x12345678};
 assert(imports.register_handler(key,&add_handler));assert(!imports.register_handler(key,&add_handler));
 assert(imports.bind_syscall(0x123,key));assert(!imports.bind_syscall(0x123,key));
 ben10::allegrex::Cpu cpu{};cpu.gpr[4]=17;cpu.gpr[5]=25;
 assert(imports.dispatch(cpu,0x123));assert(cpu.gpr[2]==42&&cpu.gpr[0]==0);assert(!imports.dispatch(cpu,0x124));
 ThreadScheduler sched;auto a=sched.create(0x08801000,0,0x09fff000,40);auto b=sched.create(0x08802000,0,0x09ffe000,10);
 assert(a&&b&&!sched.create(0x08802001,0,0x09ffd000,1));assert(sched.start(a)&&sched.start(b));
 assert(sched.schedule()==b);assert(sched.sleep(b,3));assert(sched.schedule()==a);sched.tick(3);assert(sched.schedule()==b);
 assert(sched.suspend(b)&&sched.resume(b));assert(sched.exit(a));
 Vfpu v;assert(v.set(0,1)&&v.set(1,2)&&v.set(2,3)&&v.set(3,4));
 assert(v.set(4,10)&&v.set(5,20)&&v.set(6,30)&&v.set(7,40));assert(v.add(8,0,4,4));
 assert(v.get(8)==11&&v.get(11)==44);assert(v.multiply(12,0,4,4));float d=0;assert(v.dot(d,0,4,4)&&d==300);assert(!v.add(127,0,4,4));
 GeRendererBridge ge;GeRendererBridge::Vertex tri[3]={{0,0,0,0,0,0xffffffff},{480,0,0,1,0,0xffffffff},{0,272,0,0,1,0xffffffff}};
 assert(ge.submit(GeRendererBridge::Primitive::Triangles,tri,3));assert(!ge.submit(GeRendererBridge::Primitive::Triangles,tri,2));
 GeRendererBridge::Vertex mapped{};assert(GeRendererBridge::map_psp_viewport(tri[1],mapped));assert(std::fabs(mapped.x-400.0f)<0.001f);assert(ge.batches().size()==1);
 return 0;
}
