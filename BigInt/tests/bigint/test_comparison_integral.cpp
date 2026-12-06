#include <gtest/gtest.h>

#include <charconv>
#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

using bigint_test::expectComparisons;
using bigint_test::expectRepresentation;
using tester = bigint_test::Inspector;
using Order = std::strong_ordering;

namespace {

template <typename T>
class BigintIntegralComparisonTyped : public ::testing::Test {};

using IntegralTypes = ::testing::Types<
    bool, char, signed char, unsigned char,
    short, unsigned short, int, unsigned int,
    long, unsigned long, long long, unsigned long long,
    wchar_t, char8_t, char16_t, char32_t
>;
TYPED_TEST_SUITE(BigintIntegralComparisonTyped, IntegralTypes);

// Built-in formatting and ordering are independent of BigInt's limb algorithms.
template <std::integral T>
std::string integerText(const T value) {
    if constexpr (std::same_as<T, bool>) {
        return value ? "1" : "0";
    } else {
        char buffer[std::numeric_limits<T>::digits10 + 4];
        const auto result = std::to_chars(buffer, buffer + sizeof(buffer), +value);
        if (result.ec != std::errc{}) {
            throw std::logic_error("Test integer formatting failed");
        }
        return {buffer, result.ptr};
    }
}

} // namespace

TYPED_TEST(BigintIntegralComparisonTyped, ExactOrderingAcrossTypeRange) {
    using T = TypeParam;
    using Limits = std::numeric_limits<T>;
    const T cases[]{ T{0}, T{1}, Limits::lowest(), Limits::max(),
        static_cast<T>(Limits::lowest() + 1), static_cast<T>(Limits::max() - 1) };
    for (const T lhs : cases) {
        const std::string text = integerText(lhs);
        const BigInt value{std::string_view{text}};
        for (const T rhs : cases) {
            SCOPED_TRACE(::testing::Message() << text << " vs " << integerText(rhs));
            expectComparisons(value, rhs, lhs <=> rhs);
        }
    }
}

TYPED_TEST(BigintIntegralComparisonTyped, MagnitudesBeyondOperandCapacity) {
    using T = TypeParam;
    const std::string magnitude = "1" + std::string(std::numeric_limits<T>::digits10 + 2, '0');
    const BigInt positive{std::string_view{magnitude}};
    const BigInt negative = -positive;
    for (const T rhs : {std::numeric_limits<T>::lowest(), T{0}, std::numeric_limits<T>::max()}) {
        SCOPED_TRACE(integerText(rhs));
        expectComparisons(positive, rhs, Order::greater);
        expectComparisons(negative, rhs, Order::less);
    }
}

TEST(BigintIntegralComparison, LimbBoundariesAndUnsignedExtremes) {
    using U = std::uint64_t;
    using I = std::int64_t;
    expectComparisons(BigInt{"999999999999999999"}, U{STORAGE_MAX}, Order::equal);
    expectComparisons(BigInt{"999999999999999999"}, U{STORAGE_MASK}, Order::less);
    expectComparisons(BigInt{"1000000000000000000"}, U{STORAGE_MASK}, Order::equal);
    expectComparisons(BigInt{"1000000000000000001"}, U{STORAGE_MASK}, Order::greater);
    expectComparisons(BigInt{"1999999999999999999"}, U{2000000000000000000ULL}, Order::less);
    expectComparisons(BigInt{"2000000000000000001"}, U{2000000000000000000ULL}, Order::greater);
    expectComparisons(BigInt{"18446744073709551614"}, std::numeric_limits<U>::max(), Order::less);
    expectComparisons(BigInt{"18446744073709551615"}, std::numeric_limits<U>::max(), Order::equal);
    expectComparisons(BigInt{"18446744073709551616"}, std::numeric_limits<U>::max(), Order::greater);
    expectComparisons(BigInt{"-1"}, std::numeric_limits<U>::max(), Order::less);
    expectComparisons(BigInt{"9223372036854775808"}, std::numeric_limits<I>::max(), Order::greater);
    expectComparisons(BigInt{"-9223372036854775809"}, std::numeric_limits<I>::min(), Order::less);
    expectComparisons(BigInt{"-9223372036854775808"}, std::numeric_limits<I>::min(), Order::equal);
    expectComparisons(BigInt{"-9223372036854775807"}, std::numeric_limits<I>::min(), Order::greater);
    expectComparisons(BigInt{"-1000000000000000001"}, I{-1000000000000000000LL}, Order::less);
    expectComparisons(BigInt{"1000000000000000000000000000000000000"}, U{0}, Order::greater);
}

TEST(BigintIntegralComparison, CheckedOperationsRejectNonNormalisedOperands) {
    BigInt invalid;
    tester::load(invalid, {0}, true);
    EXPECT_THROW(static_cast<void>(invalid <=> 0), std::logic_error);
    EXPECT_THROW(static_cast<void>(0 <=> invalid), std::logic_error);
    EXPECT_THROW(static_cast<void>(invalid == 0), std::logic_error);
    EXPECT_THROW(static_cast<void>(0 == invalid), std::logic_error);
    expectRepresentation(invalid, {0}, true);
}
