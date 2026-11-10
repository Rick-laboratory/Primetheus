# Primetheus

<p align="center"><img src="banner.png" alt="Primetheus" width="300"></p>

A C++17 **segmented prime counter** with packed bitsets and parallel workers. Count primes in the inclusive range `2..limit`, choose the worker count and segment size, and measure elapsed wall time.

## Build and run

A C++17 compiler and CMake 3.16+ are required. There are no third-party runtime libraries beyond the compiler's standard library.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For Ninja or Make:

```sh
./build/primetheus
./build/primetheus 10000000 4 250000
./build/primetheus --help
```

For a Visual Studio generator, run `build\Release\primetheus.exe`. The existing [Visual Studio project](Primetheus.vcxproj) is also available.

## Parameters

| Position | Default | Supported range |
| --- | --- | --- |
| Prime-count limit | 1,000,000 | 0–10¹² |
| Workers | 0: automatic, capped at 32 | 0–256 |
| Integers per segment | 2,500,000 | 1–16,000,000 |

Automatic mode handles a missing hardware-concurrency hint. The actual worker count is limited to the number of segments, so a small input may use one worker. Large limits can take substantial time; the default is a quick demonstration.

## Implementation

- [primes.hpp](primes.hpp) exposes `count_primes`, options and integer square root.
- [primes.cpp](primes.cpp) builds base primes through `sqrt(limit)`, then distributes segments through an atomic counter.
- Each worker owns one packed bitset, marks composites and returns a local count. Futures propagate worker failures and ensure workers finish before shared state is released.
- [main.cpp](main.cpp) handles arguments, reporting and `steady_clock` timing.
- [tests/primes_test.cpp](tests/primes_test.cpp) checks the count against independent trial division and known larger values.

There is no global accumulator. The current implementation marks all multiples in each segment; it does not claim to use a wheel before sieving. The earlier post-sieve divisibility filter was redundant and has been removed.

A worker bitset takes approximately `ceil(segment_size / 8)` bytes. Total memory also includes base primes, task state, thread stacks and runtime overhead; it is not a fixed 13 MB guarantee.

## Validation and performance

Tests cover every limit from 0 through 200 with several worker counts and awkward segment boundaries, plus:

| Limit | Prime count |
| --- | ---: |
| 10⁶ | 78,498 |
| 10⁷ | 664,579 |

The original project reported about **188 seconds for 10¹² on a Ryzen 9 3950X with 32 threads**, producing **37,607,912,018 primes**. That is a historical author-reported result, not a benchmark reproduced for this revision. Compiler, settings, workload and memory measurement affect comparisons. This maintenance pass validated through 10⁷.

## License and contact

The existing [Server Side Public License](LICENSE) is retained. See [commercial licensing](COMMERCIAL.md) for contact details.

Created by [Rick Armbruster](https://github.com/Rick-laboratory).
