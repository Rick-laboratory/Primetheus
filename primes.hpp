#pragma once
#include <cstddef>
#include <cstdint>

namespace primetheus {
constexpr std::uint64_t maximum_limit = 1'000'000'000'000ULL;

struct Options {
    unsigned threads = 0; // Automatic: hardware concurrency, capped at 32.
    std::size_t segment_size = 2'500'000; // Integers per worker segment; one bit each.
};

std::uint64_t integer_sqrt(std::uint64_t value) noexcept;
/// Count primes in the inclusive range [2, limit]. No global accumulator.
std::uint64_t count_primes(std::uint64_t limit, Options options = {});
} // namespace primetheus
