#pragma once
#include <array>
#include <cstdint>
namespace psp::v492 {
// Diagnostic only. These are actual distinct presenter intervals, not proof
// of different image content or physical LCD scanout. The original game
// often emits one image per two virtual VBlanks; do not change that timing.
struct Budget{
 static constexpr std::array<std::uint32_t,10> upper{16667,25000,33333,34000,40000,50000,66667,100000,150000,250000};
 std::array<std::uint64_t,11> bins{};std::uint64_t count{};
 void record(std::uint64_t us)noexcept{
  unsigned i=0;while(i<upper.size()&&us>upper[i])++i;
  ++bins[i];++count;
 }
 std::uint64_t through(unsigned i)const noexcept{std::uint64_t n=0;for(unsigned j=0;j<=i&&j<bins.size();++j)n+=bins[j];return n;}
 std::uint32_t percentile(unsigned q)const noexcept{
  if(!count||!q||q>100)return 0;
  const auto target=(count*q+99u)/100u;std::uint64_t n=0;
  for(unsigned i=0;i<bins.size();++i){n+=bins[i];if(n>=target)return i<upper.size()?upper[i]:0xffffffffu;}
  return 0;
 }
 void reset()noexcept{bins={};count=0;}
};
}
