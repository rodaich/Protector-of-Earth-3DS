#pragma once
#include <cstdint>
#include <span>
#include <string>
namespace ben10 {
[[nodiscard]] std::string sha256_hex(std::span<const std::uint8_t> bytes);
}
