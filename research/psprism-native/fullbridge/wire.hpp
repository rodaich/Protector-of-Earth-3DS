#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace prism02 {
// C++ ABI isolated on either side. This is not the backend State layout.
// CPU context uses the original runtime's physical VFPU lane order.
struct Wire {
 std::array<std::uint32_t,32> gpr{},fpr{};
 std::array<std::uint32_t,128> vfpu{};
 std::array<std::uint32_t,16> ctrl{};
 std::uint32_t hi{},lo{},pc{},fcr31{};
 std::uint8_t* ram{};
 std::uint32_t ram_base{},ram_size{};
 void* opaque{};
 std::uint32_t(*read)(void*,unsigned,std::uint32_t,std::uint32_t){};
 void(*write)(void*,unsigned,std::uint32_t,std::uint32_t){};
 // Reads/writes may throw through C++ ABI; outer Runtime error handler owns
 // the original diagnostic. No raw VRAM pointer or external observer bypass.
};
// Kind 1/2/4 = scalar width. 5/6 = MIPS left/right merge. Same on write.
inline constexpr unsigned context_index(unsigned prism_index){
 return ((prism_index%32u)/4u)*16u+(prism_index%4u)*4u+prism_index/32u;
}
enum class Result:std::uint32_t{BoundaryImport,Slice,ExitOutside,Fault,Unsupported,InvalidPC};
struct Outcome{Result result{};std::uint32_t pc{},reason{},fault_pc{},fault_address{},fault_word{};std::uint32_t direct_entries{},helper_steps{};};
}
extern "C" prism02::Outcome prism02_engine_run(prism02::Wire*,std::uint32_t);
