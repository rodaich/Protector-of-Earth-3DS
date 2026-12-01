#include "psp_ge_runtime.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
using namespace ben10::allegrex;
struct Sink { unsigned triangles=0; };
static void triangle(void *u,const PoeGePipelineVertex*,const PoeGePipelineVertex*,const PoeGePipelineVertex*) {
    ++static_cast<Sink*>(u)->triangles;
}
static std::uint32_t cmd(std::uint8_t op,std::uint32_t p) { return (std::uint32_t(op)<<24)|(p&0x00FFFFFFu); }
int main() {
    PspMachine machine;
    PspGeRuntime ge(machine);
    constexpr std::uint32_t list=0x08001000, verts=0x08002000;
    const std::array<float,9> xyz={-0.5f,-0.5f,0.0f,0.5f,-0.5f,0.0f,0.0f,0.5f,0.0f};
    const std::array<std::uint32_t,13> dl={
        cmd(0x10,0x00080000), cmd(0x01,0x002000), cmd(0x12,3u<<7),
        cmd(0x42,0x3F8000),cmd(0x43,0x3F8000),cmd(0x44,0x3F8000),
        cmd(0x45,0),cmd(0x46,0),cmd(0x47,0),
        cmd(0x04,(3u<<16)|3u),cmd(0x0C,0),
        cmd(0x0C,0),cmd(0x0C,0)
    };
    assert(machine.memory().write_block(verts,reinterpret_cast<const std::uint8_t*>(xyz.data()),sizeof(xyz)));
    assert(machine.memory().write_block(list,reinterpret_cast<const std::uint8_t*>(dl.data()),sizeof(dl)));
    Sink sink;PoeGeExecReport report{};
    const auto result=ge.execute_display_list(list,32,&triangle,&sink,&report);
    assert(result==POE_GE_EXEC_OK);
    assert(report.ended==1&&report.pipeline.triangles_emitted==1&&sink.triangles==1);
    return 0;
}
