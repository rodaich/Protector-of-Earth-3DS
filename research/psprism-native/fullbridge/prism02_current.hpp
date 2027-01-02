#pragma once
#include <cstdint>
#include <string>
namespace psprecomp{class Runtime;struct AllegrexContext;}
namespace prism02 {
bool contains(std::uint32_t) noexcept;
void dispatch(psprecomp::Runtime&,psprecomp::AllegrexContext&);
std::string report();
}
