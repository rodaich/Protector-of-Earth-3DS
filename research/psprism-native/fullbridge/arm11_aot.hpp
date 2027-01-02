#pragma once
#include <prism_backend/runtime.hpp>
namespace prism_backend::arm11 {
bool prepare_store(State&,std::uint32_t,std::uint32_t,unsigned);
std::uint32_t load_linked(State&,std::uint32_t);
std::uint32_t store_conditional(State&,std::uint32_t,std::uint32_t,std::uint32_t);
}
