#pragma once
#include <cstdint>
namespace cgx04 {void configure(unsigned);struct Stats{std::uint64_t calls,eligible,omitted_words,failed;};Stats stats();}
