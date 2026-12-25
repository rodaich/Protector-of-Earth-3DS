#pragma once
#include <array>
#include <cstdint>
namespace psp::v504 {
enum class Mode: unsigned { All, Medium, Large, Color, Oversize };
constexpr Mode parse(int c)noexcept{return c=='N'?Mode::Medium:c=='L'?Mode::Large:c=='C'?Mode::Color:c=='X'?Mode::Oversize:Mode::All;}
constexpr bool selected(Mode mode,unsigned sig,unsigned n)noexcept{
 return mode==Mode::All||(mode==Mode::Medium&&n>8u)||(mode==Mode::Large&&n>=64u)||
     (mode==Mode::Color&&(sig==483u||sig==499u))||(mode==Mode::Oversize&&n>1024u);
}
constexpr unsigned signature_index(unsigned sig)noexcept{
 return sig==483u?0u:sig==39u?1u:sig==20519u?2u:sig==499u?3u:4u;
}
constexpr unsigned bucket(unsigned n)noexcept{return n<=8u?0u:n<=32u?1u:n<=63u?2u:n<=1024u?3u:4u;}
constexpr std::array<unsigned,4> signatures{{483u,39u,20519u,499u}};
struct Cell{std::uint64_t calls{},vertices{},raw_bytes{},canonical_bytes{};};
struct Census{std::array<std::array<Cell,5>,4> cells{};
 void record(unsigned sig,unsigned n,unsigned stride,unsigned canon)noexcept{
  unsigned i=signature_index(sig);if(i>=cells.size())return;
  auto &x=cells[i][bucket(n)];++x.calls;x.vertices+=n;x.raw_bytes+=std::uint64_t(n)*stride;x.canonical_bytes+=std::uint64_t(n)*canon;
 }
};
}
