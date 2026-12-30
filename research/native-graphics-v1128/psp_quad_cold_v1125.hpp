#pragma once
#include <bit>
#include <cstdint>
namespace psp::v1125 {
// Exact low-frequency VFPU quad access. Sharing a single native cold function
// per encoded view avoids duplicating the slow MMIO/RAM path in every hot block.
template<unsigned R,class C,class M> __attribute__((noinline,cold)) void load(C&ctx,const M&m,std::uint32_t a){
 const float v[4]{std::bit_cast<float>(m.aot_load32(a+0u)),std::bit_cast<float>(m.aot_load32(a+4u)),std::bit_cast<float>(m.aot_load32(a+8u)),std::bit_cast<float>(m.aot_load32(a+12u))};ctx.template write_vfpu_vector_ct<R,4u>(v);
}
template<unsigned R,class C,class M> __attribute__((noinline,cold)) void store(C&ctx,const M&m,std::uint32_t a){
 float v[4]{};ctx.template read_vfpu_vector_ct<R,4u>(v);m.aot_store32(a+0u,std::bit_cast<std::uint32_t>(v[0]));m.aot_store32(a+4u,std::bit_cast<std::uint32_t>(v[1]));m.aot_store32(a+8u,std::bit_cast<std::uint32_t>(v[2]));m.aot_store32(a+12u,std::bit_cast<std::uint32_t>(v[3]));
}
}
