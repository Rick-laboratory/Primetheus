#include "primes.hpp"
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
bool trial_prime(std::uint64_t value) {
    if (value < 2) return false;
    for (std::uint64_t divisor = 2; divisor <= value / divisor; ++divisor) {
        if (value % divisor == 0) return false;
    }
    return true;
}
} // namespace

int main() {
    try {
        std::uint64_t expected = 0;
        for (std::uint64_t limit = 0; limit <= 200; ++limit) {
            if (trial_prime(limit)) ++expected;
            for (unsigned workers : {1u, 2u, 7u}) {
                for (std::size_t segment : {std::size_t{1}, std::size_t{7}, std::size_t{31}}) {
                    require(primetheus::count_primes(limit, {workers, segment}) == expected,
                            "Mismatch with independent trial division.");
                }
            }
        }
        require(primetheus::count_primes(1'000'000, {4, 1001}) == 78'498, "pi(10^6) mismatch.");
        require(primetheus::count_primes(10'000'000, {4, 250'000}) == 664'579, "pi(10^7) mismatch.");
        for (std::uint64_t value = 0; value < 10000; ++value) {
            const auto root = primetheus::integer_sqrt(value);
            require(root * root <= value && (root + 1) * (root + 1) > value, "Integer sqrt mismatch.");
        }
        require(primetheus::integer_sqrt(std::numeric_limits<std::uint64_t>::max()) ==
                4'294'967'295ULL, "Maximum uint64 sqrt mismatch.");
        bool rejected = false;
        try { (void)primetheus::count_primes(100, {1, 0}); }
        catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Zero segment accepted.");
        std::cout << "Independent small-range, segment boundary, parallel and known-count tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
