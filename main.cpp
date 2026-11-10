#include "primes.hpp"
#include <charconv>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
std::uint64_t parse_number(std::string_view text) {
    std::uint64_t value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) {
        throw std::invalid_argument("Arguments must be nonnegative decimal integers.");
    }
    return value;
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && (std::string_view(argv[1]) == "--help" || std::string_view(argv[1]) == "-h")) {
        std::cout << "Usage: primetheus [limit] [threads] [segment-size]\n"
                     "Defaults: limit=1000000, threads=0 (automatic, at most 32), segment=2500000.\n"
                     "Bounds: limit 0..10^12, threads 0..256, segment 1..16000000.\n";
        return 0;
    }
    try {
        if (argc > 4) throw std::invalid_argument("Too many arguments. Use --help.");
        const std::uint64_t limit = argc >= 2 ? parse_number(argv[1]) : 1'000'000;
        primetheus::Options options;
        if (argc >= 3) {
            const auto threads = parse_number(argv[2]);
            if (threads > 256) throw std::invalid_argument("Thread count must be 0..256.");
            options.threads = static_cast<unsigned>(threads);
        }
        if (argc >= 4) {
            const auto segment = parse_number(argv[3]);
            if (segment > 16'000'000) throw std::invalid_argument("Segment size is too large.");
            options.segment_size = static_cast<std::size_t>(segment);
        }
        const auto start = std::chrono::steady_clock::now();
        const auto count = primetheus::count_primes(limit, options);
        const double seconds = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        std::cout << "Primes <= " << limit << ": " << count << '\n'
                  << "Wall time: " << std::fixed << std::setprecision(6) << seconds << " s\n"
                  << "Segment: " << options.segment_size << " integers; worker bitset: "
                  << (options.segment_size + 7) / 8 << " bytes\n";
        return 0;
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
