#include "bigint/bigint.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;
constexpr std::size_t operand_count = 8;
constexpr std::size_t sample_count = 5;
constexpr double target_seconds = 0.075;
constexpr std::size_t max_iterations = 1U << 24;

static_assert(DEBUGMODE == 0, "Disable BigInt diagnostics for benchmarking");

// Make the object escape, including under LTO. The memory clobber also
// prevents loop-invariant inputs from being assumed unchanged across calls.
// This benchmark intentionally targets GCC and Clang, not MSVC.
template <typename T>
inline void consume(const T& value) noexcept {
    __asm__ __volatile__("" : : "g"(&value) : "memory");
}

struct Result {
    std::string operation;
    std::size_t size;
    std::size_t iterations;
    double minimum_ns;
    double median_ns;
    double maximum_ns;
};

// Fixed algorithm rather than uniform_int_distribution (whose mapping can
// differ between standard libraries). Unsigned arithmetic wraps by design.
std::string decimal(std::size_t digits, std::uint64_t seed, char leading) {
    std::string result(digits, '0');
    result[0] = leading;
    for (std::size_t i = 1; i < digits; ++i) {
        seed = seed * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
        result[i] = static_cast<char>('0' + ((seed >> 32) % 10));
    }
    return result;
}

struct Operands {
    std::string text;
    BigInt a;
    BigInt b;
    BigInt divisor;

    Operands(std::size_t digits, std::uint64_t seed)
        : text(decimal(digits, seed, '9')),
          a(text),
          b(decimal(digits, seed + 101, '4')),
          divisor(decimal(std::max<std::size_t>(1, digits / 2), seed + 211, '7')) {}
};

template <typename Work>
double time_batch(std::size_t iterations, const Work& work) {
    const auto start = Clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        // Escape the result before destruction, which is also timed.
        auto result = work(i % operand_count);
        consume(result);
    }
    return Seconds(Clock::now() - start).count();
}

template <typename Work>
Result measure(std::string_view name, std::size_t size, const Work& work,
               bool fixed_workload = false) {
    // Warm-up and calibration are deliberately excluded from the samples.
    std::size_t iterations = fixed_workload ? 1 : operand_count;
    double elapsed = time_batch(iterations, work);
    if (!fixed_workload) {
        while (elapsed < target_seconds && iterations < max_iterations) {
            const double factor = std::clamp(target_seconds / std::max(elapsed, 1e-9), 2.0, 16.0);
            const auto next = static_cast<std::size_t>(static_cast<double>(iterations) * factor);
            // Use complete cycles through the same eight deterministic operands.
            iterations = std::min(max_iterations, ((next + operand_count - 1) / operand_count) * operand_count);
            elapsed = time_batch(iterations, work);
        }
    }

    std::array<double, sample_count> samples{};
    for (auto& sample : samples) {
        sample = time_batch(iterations, work) * 1e9 / static_cast<double>(iterations);
    }
    std::sort(samples.begin(), samples.end());
    return {std::string(name), size, iterations, samples.front(),
            samples[samples.size() / 2], samples.back()};
}

// PR #83 implements this exact descending multiplication pattern. Prefer
// the real library method if the checked-out revision exposes it.
template <typename Integer>
constexpr bool has_factorial = requires(const Integer& value) { value.factorial(); };

template <typename Integer>
Integer demo_factorial(const Integer& value, std::uint64_t n) {
    if constexpr (has_factorial<Integer>) {
        return value.factorial();
    } else {
        Integer result = 1;
        while (n != 0) {
            result = result * n;
            --n;
        }
        return result;
    }
}

void arithmetic_suite(std::vector<Result>& results, std::size_t digits) {
    std::vector<Operands> inputs;
    inputs.reserve(operand_count);
    for (std::size_t i = 0; i < operand_count; ++i) {
        inputs.emplace_back(digits, UINT64_C(481) + i * UINT64_C(1009));
    }
    const BigInt small_divisor(97);
    const BigInt shift(128);

    // Inputs are prepared once; only the operation and its result lifetime
    // are timed. Read-only operands prevent progressive growth across trials.
    const auto run = [&](std::string_view name, const auto& work) {
        results.push_back(measure(name, digits, [&](std::size_t i) {
            const auto& input = inputs[i];
            consume(input);
            return work(input);
        }));
    };
    run("add", [](const auto& x) { return x.a + x.b; });
    run("subtract", [](const auto& x) { return x.a - x.b; });
    run("multiply", [](const auto& x) { return x.a * x.b; });
    run("divide (half size)", [](const auto& x) { return x.a / x.divisor; });
    run("remainder (half size)", [](const auto& x) { return x.a % x.divisor; });
    run("divide by 97", [&](const auto& x) { return x.a / small_divisor; });
    run("left shift 128", [&](const auto& x) { return x.a << shift; });
    // Use at least 180 digits for right-shift throughput to avoid trivially
    // shifting all bits out. The 18-digit case is still useful as a fast path.
    run("right shift 128", [&](const auto& x) { return x.a >> shift; });
    run("parse decimal", [](const auto& x) { return BigInt(x.text); });
    run("format decimal", [](const auto& x) { return x.a.toStringDec(); });
    run("format scientific", [](const auto& x) { return x.a.toStringSci(); });
}

void print_table(const std::vector<Result>& results, bool factorial) {
    const double scale = factorial ? 1e6 : 1.0;
    std::cout << '\n' << (factorial ? "Factorial: milliseconds per computation" : "Arithmetic and conversion: nanoseconds per operation") << '\n';
    std::cout << std::left << std::setw(26) << "Operation"
              << std::right << std::setw(9) << (factorial ? "n" : "Digits")
              << std::setw(12) << "Ops/sample"
              << std::setw(15) << "Min"
              << std::setw(15) << "Median"
              << std::setw(15) << "Max" << '\n';
    std::cout << std::string(92, '-') << '\n';
    std::cout << std::fixed << std::setprecision(3);
    for (const auto& row : results) {
        std::cout << std::left << std::setw(26) << row.operation
                  << std::right << std::setw(9) << row.size
                  << std::setw(12) << row.iterations
                  << std::setw(15) << row.minimum_ns / scale
                  << std::setw(15) << row.median_ns / scale
                  << std::setw(15) << row.maximum_ns / scale << '\n';
    }
}
} // namespace

int main() {
    try {
        std::vector<Result> arithmetic;
        std::vector<Result> factorial;
        const auto start = Clock::now();

        for (const std::size_t digits : {18U, 180U, 1800U, 9000U}) {
            arithmetic_suite(arithmetic, digits);
        }
        for (const std::uint64_t n : {1000ULL, 5000ULL, 10000ULL}) {
            const BigInt input(n);
            factorial.push_back(measure("factorial", static_cast<std::size_t>(n), [&](std::size_t) {
                consume(input);
                return demo_factorial(input, n);
            }, true));
        }
        const auto total = Seconds(Clock::now() - start).count();

        // No console output until all timing is complete.
        std::cout << "BigInt demo benchmark v1\n"
                  << "Compiler: " << __VERSION__ << '\n'
                  << "Pointer width: " << sizeof(void*) * 8 << " bits\n"
                  << "Limb digits: " << LIMB_DIGITS << '\n'
                  << "Samples per case: " << sample_count << '\n'
                  << "Factorial implementation: "
                  << (has_factorial<BigInt> ? "BigInt::factorial" : "PR #83 descending-loop equivalent") << '\n';
#ifdef NDEBUG
        std::cout << "NDEBUG: enabled\n";
#else
        std::cout << "NDEBUG: disabled (use Release)\n";
#endif
        print_table(arithmetic, false);
        print_table(factorial, true);
        std::cout << "\nTotal benchmark wall time (including warm-up): "
                  << std::fixed << std::setprecision(2) << total << " s\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Benchmark failed: " << error.what() << '\n';
        return 1;
    }
}
