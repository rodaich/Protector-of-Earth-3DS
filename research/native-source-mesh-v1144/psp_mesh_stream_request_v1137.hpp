#pragma once
#include <atomic>
#include <cstdint>
#include <string_view>
namespace psp::v1137 {
// HLE-side nonblocking mailbox. Only known original primary R4M names;
// unknown files and non-primary chunks always keep original rendering.
inline std::atomic<bool> enabled{false};inline std::atomic<std::uint32_t> mail{};
inline void(*signal)()noexcept=nullptr;
inline std::uint32_t code(std::string_view path)noexcept{
 const auto slash=path.find_last_of("/\\:");if(slash!=std::string_view::npos)path.remove_prefix(slash+1u);
 if(path.size()!=9||path[2]!='_'||path[5]!='.'||path[0]<'0'||path[0]>'9'||path[1]<'0'||path[1]>'9'||path[3]!='0'||path[4]!='1')return 0;
 const auto lower=[](char c){return c>='A'&&c<='Z'?char(c-'A'+'a'):c;};if(lower(path[6])!='r'||path[7]!='4'||lower(path[8])!='m')return 0;
 return unsigned(path[0]-'0')*10u+unsigned(path[1]-'0')+1u; // group+1, suffix fixed _01
}
inline void request(std::string_view path)noexcept{
 if(!enabled.load(std::memory_order_acquire))return;const auto c=code(path);if(!c)return;
 auto old=mail.load(std::memory_order_relaxed);if((old&0x3ffu)==c)return;
 auto seq=(old>>10)+1u;if(seq>=0x400000u)seq=1u;
 mail.store((seq<<10)|c,std::memory_order_release);if(signal)signal();
}
}
