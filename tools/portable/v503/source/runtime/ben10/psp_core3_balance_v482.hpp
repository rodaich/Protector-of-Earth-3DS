#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
namespace psp::v482 {
// Owner-only controller. Adjust after a bounded batch, using byte/time
// throughput, rather than equal byte splits. No GPU access, no new permissions.
struct Balance {
 unsigned share_q12=1536,min_share=1536,max_share=1536,samples{};
 std::uint64_t owner_bytes{},helper_bytes{},owner_ns{},worker_ns{},wait_ns{},updates{},eligible{};
 std::size_t tail(std::size_t n)const noexcept{
   return static_cast<std::size_t>(std::min<std::uint64_t>(std::uint64_t(n)*share_q12/4096u,1280u<<10));
 }
 void observe(std::size_t total,std::size_t mid,std::uint64_t own,std::uint64_t work,std::uint64_t wait)noexcept{
   if(total<64u*1024u||total>8u*1024u*1024u||!mid||mid>=total||own==0||work==0||own>500000000u||work>500000000u||wait>500000000u)return;
   owner_bytes+=mid;helper_bytes+=total-mid;owner_ns+=own;worker_ns+=work;wait_ns+=wait;++eligible;
   if(++samples<32)return;
   // Both products < 8MiB*32 * 500ms*32, below uint64 range.
   auto a=helper_bytes*owner_ns,b=owner_bytes*worker_ns;
   while(std::max(a,b)>(1ull<<49)){a>>=1;b>>=1;}
   unsigned desired=a+b?static_cast<unsigned>(a*4096u/(a+b)):share_q12;
   if(wait_ns>owner_ns/8u)desired=desired>128u?desired-128u:0u;
   desired=std::clamp(desired,1024u,1843u);
   // Limit changes to ~3% of the full buffer per batch, prevent oscillation.
   if(desired>share_q12)share_q12+=std::min(desired-share_q12,128u);
   else share_q12-=std::min(share_q12-desired,128u);
   min_share=std::min(min_share,share_q12);max_share=std::max(max_share,share_q12);
   ++updates;samples=0;owner_bytes=helper_bytes=owner_ns=worker_ns=wait_ns=0;
 }
};
inline Balance balance;
}
