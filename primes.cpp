#include "primes.hpp"
#include <algorithm>
#include <atomic>
#include <future>
#include <stdexcept>
#include <thread>
#include <vector>

namespace primetheus {
std::uint64_t integer_sqrt(std::uint64_t value) noexcept {
    std::uint64_t result = 0;
    std::uint64_t bit = std::uint64_t{1} << 62;
    while (bit > value) bit >>= 2;
    while (bit != 0) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

namespace {
std::vector<std::uint64_t> base_primes(std::uint64_t limit) {
    if (limit < 2) return {};
    std::vector<bool> prime(static_cast<std::size_t>(limit + 1), true);
    prime[0] = prime[1] = false;
    for (std::uint64_t divisor = 2; divisor <= limit / divisor; ++divisor) {
        if (!prime[static_cast<std::size_t>(divisor)]) continue;
        for (std::uint64_t multiple = divisor * divisor; multiple <= limit; multiple += divisor) {
            prime[static_cast<std::size_t>(multiple)] = false;
        }
    }
    std::vector<std::uint64_t> result;
    for (std::uint64_t value = 2; value <= limit; ++value) {
        if (prime[static_cast<std::size_t>(value)]) result.push_back(value);
    }
    return result;
}
} // namespace

std::uint64_t count_primes(std::uint64_t limit, Options options) {
    if (limit > maximum_limit) throw std::invalid_argument("Limit must be at most 10^12.");
    if (options.threads > 256) throw std::invalid_argument("Thread count must be 0..256.");
    if (options.segment_size < 1 || options.segment_size > 16'000'000) {
        throw std::invalid_argument("Segment size must be 1..16000000 integers.");
    }
    if (limit < 2) return 0;
    if (options.threads == 0) {
        options.threads = std::clamp(std::thread::hardware_concurrency(), 1u, 32u);
    }

    const auto primes = base_primes(integer_sqrt(limit));
    const std::uint64_t segment_count = (limit - 2) / options.segment_size + 1;
    const unsigned workers = static_cast<unsigned>(
        std::min<std::uint64_t>(options.threads, segment_count));
    std::atomic<std::uint64_t> next_segment{0};

    const auto worker = [&] {
        std::vector<std::uint8_t> bits((options.segment_size + 7) / 8);
        std::uint64_t local_count = 0;
        for (;;) {
            const std::uint64_t segment = next_segment.fetch_add(1, std::memory_order_relaxed);
            if (segment >= segment_count) break;
            const std::uint64_t low = 2 + segment * options.segment_size;
            const std::uint64_t high = std::min(limit, low + options.segment_size - 1);
            std::fill(bits.begin(), bits.end(), std::uint8_t{0xFF});

            for (const std::uint64_t prime : primes) {
                if (prime > high / prime) break;
                const auto offset = (prime - low % prime) % prime;
                const auto first = std::max(prime * prime, low + offset);
                for (auto multiple = first; multiple <= high; multiple += prime) {
                    const auto index = static_cast<std::size_t>(multiple - low);
                    bits[index >> 3] &= static_cast<std::uint8_t>(~(1u << (index & 7)));
                }
            }
            for (std::uint64_t value = low; value <= high; ++value) {
                const auto index = static_cast<std::size_t>(value - low);
                if ((bits[index >> 3] & (1u << (index & 7))) != 0) ++local_count;
            }
        }
        return local_count;
    };

    if (workers == 1) return worker();
    std::vector<std::future<std::uint64_t>> results;
    results.reserve(workers);
    for (unsigned index = 0; index < workers; ++index) {
        results.push_back(std::async(std::launch::async, worker));
    }
    std::uint64_t total = 0;
    for (auto& result : results) total += result.get();
    return total;
}
} // namespace primetheus
