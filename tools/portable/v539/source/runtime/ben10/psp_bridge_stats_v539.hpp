#pragma once
#include <cstdint>
namespace psp::v539 {
struct Stats {
    std::uint64_t batches{},spans{},logical_words{},physical_words{},saved_words{},saved_bytes{},fallbacks{},fallback_words{},failures{};
};
}
