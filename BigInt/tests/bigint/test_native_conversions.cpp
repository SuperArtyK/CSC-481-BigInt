#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

#include "test_helpers.hpp"

using bigint_test::Inspector;
using bigint_test::expectRepresentation;

namespace {
template <std::integral T>
void expectIntegral(const BigInt& source, std::optional<T> expected) {
    const auto limbs = Inspector::getLimbs(source);
    const bool negative = Inspector::getNegative(source);
    static_assert(std::same_as<decltype(source.toInt<T>()), std::optional<T>>);
    static_assert(noexcept(source.toInt<T>()));
    EXPECT_EQ(source.toInt<T>(), expected);
    expectRepresentation(source, limbs, negative);
}

template <std::integral T>
void expectIntegralLimits() {
    constexpr T max = std::numeric_limits<T>::max();
    constexpr T min = std::numeric_limits<T>::min();
    const BigInt high(max), low(min);

    expectIntegral<T>(BigInt(0), T{0});
    expectIntegral<T>(BigInt(1), T{1});
    expectIntegral<T>(high, max);
    expectIntegral<T>(high + 1, std::nullopt);
    expectIntegral<T>(high - 1, static_cast<T>(max - 1));
    expectIntegral<T>(low, min);
    expectIntegral<T>(low - 1, std::nullopt);
    expectIntegral<T>(low + 1, static_cast<T>(min + 1));
    if constexpr (std::is_signed_v<T>) {
        expectIntegral<T>(BigInt(-1), static_cast<T>(-1));
    } else {
        expectIntegral<T>(BigInt(-1), std::nullopt);
    }
    const BigInt huge("1000000000000000000000000000000000000000000000000000000000000000");
    expectIntegral<T>(huge, std::nullopt);
    expectIntegral<T>(-huge, std::nullopt);
}

template <std::floating_point T>
void expectFloat(const BigInt& source, std::optional<T> rounded,
                 std::optional<T> exact) {
    const auto limbs = Inspector::getLimbs(source);
    const bool negative = Inspector::getNegative(source);
    static_assert(std::same_as<decltype(source.toFloat<T>()), std::optional<T>>);
    static_assert(std::same_as<decltype(source.toFloatExact<T>()), std::optional<T>>);
    const auto approx = source.toFloat<T>();
    const auto lossless = source.toFloatExact<T>();
    EXPECT_EQ(approx, rounded);
    EXPECT_EQ(lossless, exact);
    if (approx) EXPECT_TRUE(std::isfinite(*approx));
    if (lossless) EXPECT_TRUE(std::isfinite(*lossless));
    expectRepresentation(source, limbs, negative);
}

template <std::floating_point T>
void expectFloatingLimits() {
    expectFloat<T>(BigInt(0), T{0}, T{0});
    expectFloat<T>(BigInt(42), T{42}, T{42});
    expectFloat<T>(BigInt(-42), T{-42}, T{-42});

    const BigInt huge("1" + std::string(std::numeric_limits<T>::max_exponent10 + 2, '0'));
    expectFloat<T>(huge, std::nullopt, std::nullopt);
    expectFloat<T>(-huge, std::nullopt, std::nullopt);

    // The precision and finite-boundary oracles below assume binary radix.
    if constexpr (std::numeric_limits<T>::radix == 2) {
        constexpr int p = std::numeric_limits<T>::digits;
        constexpr int e = std::numeric_limits<T>::max_exponent;
        const BigInt power = BigInt(1) << p;
        const T nativePower = std::ldexp(T{1}, p);
        expectFloat<T>(power - 1, nativePower - T{1}, nativePower - T{1});
        expectFloat<T>(power, nativePower, nativePower);
        expectFloat<T>(power + 2, nativePower + T{2}, nativePower + T{2});

        // Midpoint: exact conversion must fail; accept either adjacent
        // result rather than imposing a platform-specific tie convention.
        const BigInt midpoint = power + 1;
        const auto tie = midpoint.toFloat<T>();
        ASSERT_TRUE(tie.has_value());
        EXPECT_TRUE(*tie == nativePower || *tie == nativePower + T{2});
        EXPECT_FALSE(midpoint.toFloatExact<T>().has_value());

        // At this exponent the spacing is four. These are not ties.
        const BigInt widerPower = power << 1;
        const T nativeWiderPower = std::ldexp(T{1}, p + 1);
        expectFloat<T>(widerPower + 1, nativeWiderPower, std::nullopt);
        expectFloat<T>(widerPower + 3, nativeWiderPower + T{4}, std::nullopt);
        expectFloat<T>(-(widerPower + 3), -(nativeWiderPower + T{4}), std::nullopt);

        // An exact power of two can have many more bits than the precision.
        const int exponent = (e - 1 > 100) ? 100 : e - 1;
        const BigInt largePower = BigInt(1) << exponent;
        const T nativeLargePower = std::ldexp(T{1}, exponent);
        expectFloat<T>(largePower, nativeLargePower, nativeLargePower);
        expectFloat<T>(-largePower, -nativeLargePower, -nativeLargePower);

        // Construct the largest finite integer independently of the
        // floating-point constructor: (2^p - 1) * 2^(e-p).
        const BigInt maxInteger = (power - 1) << (e - p);
        const T max = std::numeric_limits<T>::max();
        expectFloat<T>(maxInteger, max, max);
        expectFloat<T>(-maxInteger, -max, -max);
        expectFloat<T>(maxInteger + 1, std::nullopt, std::nullopt);
        expectFloat<T>(-maxInteger - 1, std::nullopt, std::nullopt);
        if constexpr (e - p > 1) {
            expectFloat<T>(maxInteger - 1, max, std::nullopt);
            expectFloat<T>(-maxInteger + 1, -max, std::nullopt);
        }
    }
}
}

TEST(BigintNativeConversions, BooleanInterpretation) {
    expectIntegral<bool>(BigInt(0), false);
    expectIntegral<bool>(BigInt(1), true);
    expectIntegral<bool>(BigInt(-1), true);
    expectIntegral<bool>(BigInt("123456789012345678901234567890"), true);
    expectIntegral<bool>(BigInt("-123456789012345678901234567890"), true);
}

TEST(BigintNativeConversions, IntegralTypeLimits) {
    expectIntegralLimits<char>();
    expectIntegralLimits<signed char>();
    expectIntegralLimits<unsigned char>();
    expectIntegralLimits<wchar_t>();
    expectIntegralLimits<char8_t>();
    expectIntegralLimits<char16_t>();
    expectIntegralLimits<char32_t>();
    expectIntegralLimits<short>();
    expectIntegralLimits<unsigned short>();
    expectIntegralLimits<int>();
    expectIntegralLimits<unsigned int>();
    expectIntegralLimits<long>();
    expectIntegralLimits<unsigned long>();
    expectIntegralLimits<long long>();
    expectIntegralLimits<unsigned long long>();
}

TEST(BigintNativeConversions, MultiLimbIntegralOracles) {
    const BigInt value("12345678901234567890");
    expectIntegral<std::uint64_t>(value, UINT64_C(12345678901234567890));
    expectIntegral<std::int64_t>(value, std::nullopt);
    expectIntegral<std::int64_t>(BigInt("-9223372036854775808"),
                                 std::numeric_limits<std::int64_t>::min());
    expectIntegral<std::int64_t>(BigInt("9223372036854775808"), std::nullopt);
    expectIntegral<std::uint64_t>(BigInt("18446744073709551615"),
                                  std::numeric_limits<std::uint64_t>::max());
    expectIntegral<std::uint64_t>(BigInt("18446744073709551616"), std::nullopt);
    expectIntegral<std::uint64_t>(BigInt("1000000000000000000"), UINT64_C(1000000000000000000));
}

TEST(BigintNativeConversions, FloatLimitsAndPrecision) {
    expectFloatingLimits<float>();
}

TEST(BigintNativeConversions, DoubleLimitsAndPrecision) {
    expectFloatingLimits<double>();
}

TEST(BigintNativeConversions, LongDoubleLimitsAndPrecision) {
    expectFloatingLimits<long double>();
}
