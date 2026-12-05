#include <gtest/gtest.h>

#include <cmath>
#include <compare>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

using bigint_test::expectComparisons;
using bigint_test::expectRepresentation;
using tester = bigint_test::Inspector;
using Order = std::partial_ordering;

namespace {

template <typename T>
class BigintFloatComparisonTyped : public ::testing::Test {};

using FloatingTypes = ::testing::Types<float, double, long double>;
TYPED_TEST_SUITE(BigintFloatComparisonTyped, FloatingTypes);

// Independent decimal arithmetic, using neither BigInt nor floating-point formatting.
// Used only with small factors/addends and nonnegative decimal integer strings.
void multiplyAddDecimal(std::string& digits, const unsigned factor, unsigned carry) {
    for (std::size_t i = digits.size(); i-- > 0;) {
        const unsigned product = static_cast<unsigned>(digits[i] - '0') * factor + carry;
        digits[i] = static_cast<char>('0' + product % 10);
        carry = product / 10;
    }
    while (carry != 0) {
        digits.insert(digits.begin(), static_cast<char>('0' + carry % 10));
        carry /= 10;
    }
}

void decrementDecimal(std::string& digits) {
    for (std::size_t i = digits.size(); i-- > 0;) {
        if (digits[i] != '0') {
            --digits[i];
            break;
        }
        digits[i] = '9';
    }
    if (digits.size() > 1 && digits.front() == '0') {
        digits.erase(0, 1);
    }
}

// Exact maximum finite magnitude for binary floating-point types.
// The binary expansion is digits one-bits followed by max_exponent - digits zeros.
template <typename T>
std::string maximumBinaryIntegerText() {
    using Limits = std::numeric_limits<T>;
    static_assert(Limits::radix == 2 && Limits::max_exponent >= Limits::digits);
    std::string digits = "0";
    for (int i = 0; i < Limits::digits; ++i) {
        multiplyAddDecimal(digits, 2, 1);
    }
    for (int i = Limits::digits; i < Limits::max_exponent; ++i) {
        multiplyAddDecimal(digits, 2, 0);
    }
    return digits;
}

} // namespace

TYPED_TEST(BigintFloatComparisonTyped, ExactSmallValuesAndFractions) {
    using T = TypeParam;
    // All input values are exact binary fractions on supported standard platforms.
    const T operands[]{T{-43}, T{-42.75}, T{-42}, T{-41.75}, T{-1}, T{-0.5},
        -T{0}, T{0}, T{0.5}, T{1}, T{41.75}, T{42}, T{42.75}, T{43}};
    for (const int lhs : {-43, -42, -1, 0, 1, 42, 43}) {
        const BigInt value{lhs};
        for (const T rhs : operands) {
            SCOPED_TRACE(::testing::Message() << lhs << " vs " << rhs);
            // These small integer operands are exactly representable as T.
            expectComparisons(value, rhs, static_cast<T>(lhs) <=> rhs);
        }
    }
}

TYPED_TEST(BigintFloatComparisonTyped, AdjacentRepresentableValuesAndSubnormals) {
    using T = TypeParam;
    using Limits = std::numeric_limits<T>;
    expectComparisons(BigInt{0}, Limits::min(), Order::less);
    expectComparisons(BigInt{0}, -Limits::min(), Order::greater);
    if (Limits::denorm_min() > T{0} && Limits::denorm_min() < Limits::min()) {
        expectComparisons(BigInt{0}, Limits::denorm_min(), Order::less);
        expectComparisons(BigInt{0}, -Limits::denorm_min(), Order::greater);
        expectComparisons(BigInt{1}, Limits::denorm_min(), Order::greater);
        expectComparisons(BigInt{-1}, -Limits::denorm_min(), Order::less);
    }
    expectComparisons(BigInt{1}, std::nextafter(T{1}, T{0}), Order::greater);
    expectComparisons(BigInt{1}, std::nextafter(T{1}, T{2}), Order::less);
    expectComparisons(BigInt{-1}, std::nextafter(T{-1}, T{0}), Order::less);
    expectComparisons(BigInt{-1}, std::nextafter(T{-1}, T{-2}), Order::greater);
}

TYPED_TEST(BigintFloatComparisonTyped, ExactIntegerPrecisionBoundary) {
    using T = TypeParam;
    using Limits = std::numeric_limits<T>;
    if constexpr (Limits::radix == 2 && Limits::max_exponent > Limits::digits) {
        // At 2^digits, the next larger representable value is 2^digits + 2.
        const T boundary = std::ldexp(T{1}, Limits::digits);
        const T next = std::nextafter(boundary, Limits::max());
        std::string exact = "1";
        for (int i = 0; i < Limits::digits; ++i) {
            multiplyAddDecimal(exact, 2, 0);
        }
        std::string above = exact;
        multiplyAddDecimal(above, 1, 1);
        std::string nextText = above;
        multiplyAddDecimal(nextText, 1, 1);
        std::string below = exact;
        decrementDecimal(below);
        expectComparisons(BigInt{std::string_view{below}}, boundary, Order::less);
        expectComparisons(BigInt{std::string_view{exact}}, boundary, Order::equivalent);
        expectComparisons(BigInt{std::string_view{above}}, boundary, Order::greater);
        expectComparisons(BigInt{std::string_view{above}}, next, Order::less);
        expectComparisons(BigInt{std::string_view{nextText}}, next, Order::equivalent);
        expectComparisons(BigInt{"-" + above}, -boundary, Order::less);
        expectComparisons(BigInt{"-" + above}, -next, Order::greater);
    }
}

TYPED_TEST(BigintFloatComparisonTyped, MaximumFiniteValuesAndAdjacentIntegers) {
    using T = TypeParam;
    using Limits = std::numeric_limits<T>;
    if constexpr (Limits::radix == 2 && Limits::max_exponent >= Limits::digits) {
        const std::string exact = maximumBinaryIntegerText<T>();
        std::string below = exact;
        decrementDecimal(below);
        std::string above = exact;
        multiplyAddDecimal(above, 1, 1);
        expectComparisons(BigInt{std::string_view{below}}, Limits::max(), Order::less);
        expectComparisons(BigInt{std::string_view{exact}}, Limits::max(), Order::equivalent);
        expectComparisons(BigInt{std::string_view{above}}, Limits::max(), Order::greater);
        expectComparisons(BigInt{"-" + below}, -Limits::max(), Order::greater);
        expectComparisons(BigInt{"-" + exact}, -Limits::max(), Order::equivalent);
        expectComparisons(BigInt{"-" + above}, -Limits::max(), Order::less);
    }
}

TYPED_TEST(BigintFloatComparisonTyped, MagnitudesBeyondFloatingPointCapacityAndNonFiniteValues) {
    using T = TypeParam;
    using Limits = std::numeric_limits<T>;
    // One more limb than any finite T can occupy.
    const std::string magnitude = "1" + std::string(
        (1 + static_cast<std::size_t>(Limits::max_exponent10) / LIMB_DIGITS) * LIMB_DIGITS, '0');
    const BigInt positive{std::string_view{magnitude}};
    const BigInt negative = -positive;
    const BigInt zero;
    const BigInt small{42};
    const BigInt negativeSmall{-42};
    expectComparisons(positive, Limits::max(), Order::greater);
    expectComparisons(negative, -Limits::max(), Order::less);
    expectComparisons(positive, -Limits::max(), Order::greater);
    expectComparisons(negative, Limits::max(), Order::less);
    for (const BigInt* value : {&positive, &negative, &zero, &small, &negativeSmall}) {
        if constexpr (Limits::has_infinity) {
            expectComparisons(*value, Limits::infinity(), Order::less);
            expectComparisons(*value, -Limits::infinity(), Order::greater);
        }
        if constexpr (Limits::has_quiet_NaN) {
            expectComparisons(*value, Limits::quiet_NaN(), Order::unordered);
            expectComparisons(*value, -Limits::quiet_NaN(), Order::unordered);
        }
    }
}

TEST(BigintFloatComparison, Binary32ActualValueDiffersFromDecimalLiteral) {
    if constexpr (std::numeric_limits<float>::is_iec559 &&
                  std::numeric_limits<float>::radix == 2 &&
                  std::numeric_limits<float>::digits == 24) {
        expectComparisons(BigInt{"100000000000000000000"}, 1e20f, Order::less);
        expectComparisons(BigInt{"100000002004087734271"}, 1e20f, Order::less);
        expectComparisons(BigInt{"100000002004087734272"}, 1e20f, Order::equivalent);
        expectComparisons(BigInt{"100000002004087734273"}, 1e20f, Order::greater);
        expectComparisons(BigInt{"-100000002004087734272"}, -1e20f, Order::equivalent);
    }
}

TEST(BigintFloatComparison, CheckedOperationsRejectNonNormalisedOperands) {
    BigInt invalid;
    tester::load(invalid, {}, true);
    for (const double rhs : {42.0, 0.5, std::numeric_limits<double>::quiet_NaN()}) {
        EXPECT_THROW(static_cast<void>(invalid <=> rhs), std::logic_error);
        EXPECT_THROW(static_cast<void>(rhs <=> invalid), std::logic_error);
        EXPECT_THROW(static_cast<void>(invalid == rhs), std::logic_error);
        EXPECT_THROW(static_cast<void>(rhs == invalid), std::logic_error);
        expectRepresentation(invalid, {}, true);
    }
}
