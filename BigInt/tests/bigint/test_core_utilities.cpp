#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "test_arithmetic_helpers.hpp"

using bigint_test::Inspector;
using bigint_test::expectArithmeticValue;
using bigint_test::expectRepresentation;

namespace {
void expectProperties(std::string_view text, std::uintmax_t digits,
                      bool even, int sign) {
    SCOPED_TRACE(text);
    const BigInt value(text);
    const auto limbs = Inspector::getLimbs(value);
    const bool negative = Inspector::getNegative(value);

    EXPECT_EQ(value.getDigitCount(), digits);
    expectArithmeticValue(value.getDigitCountExact(), std::to_string(digits));
    EXPECT_EQ(value.isEven(), even);
    EXPECT_EQ(value.isOdd(), !even);
    EXPECT_EQ(value.sign(), sign);
    EXPECT_EQ(value.isPositive(), sign > 0);
    EXPECT_EQ(value.isNegative(), sign < 0);
    expectRepresentation(value, limbs, negative);
}
}

TEST(BigintCoreUtilities, DecimalCountAndNumericalPredicates) {
    expectProperties("0", 1, true, 0);
    expectProperties("-0", 1, true, 0);
    expectProperties("1", 1, false, 1);
    expectProperties("-1", 1, false, -1);
    expectProperties("2", 1, true, 1);
    expectProperties("-2", 1, true, -1);
    expectProperties("999999999999999999", 18, false, 1);
    expectProperties("-999999999999999999", 18, false, -1);
    expectProperties("1000000000000000000", 19, true, 1);
    expectProperties("-1000000000000000001", 19, false, -1);
    expectProperties("1000000000000000000000000000000000000", 37, true, 1);
    expectProperties("-1000000000000000000000000000000000001", 37, false, -1);
}

TEST(BigintCoreUtilities, LargeMagnitudeDigitCount) {
    const std::string magnitude = "1" + std::string(1799, '0') + "1";
    expectProperties(magnitude, 1801, false, 1);
    expectProperties("-" + magnitude, 1801, false, -1);
}

TEST(BigintCoreUtilities, MemberSwapNormalized) {
    BigInt a("-123456789012345678901234567890");
    BigInt b(7);
    const auto aLimbs = Inspector::getLimbs(a);
    const auto bLimbs = Inspector::getLimbs(b);
    static_assert(noexcept(a.swap(b)));

    a.swap(b);
    expectRepresentation(a, bLimbs, false);
    expectRepresentation(b, aLimbs, true);
    expectArithmeticValue(a, "7");
    expectArithmeticValue(b, "-123456789012345678901234567890");

    a.swap(a);
    expectRepresentation(a, bLimbs, false);
    b.swap(b);
    expectRepresentation(b, aLimbs, true);
}

TEST(BigintCoreUtilities, SwapPreservesRawRepresentation) {
    BigInt a, b;
    Inspector::load(a, {0, 0, 0}, true);
    Inspector::load(b, {}, false);
    const auto aLimbs = Inspector::getLimbs(a);
    const auto bLimbs = Inspector::getLimbs(b);

    a.swap(b);
    expectRepresentation(a, bLimbs, false);
    expectRepresentation(b, aLimbs, true);
    a.swap(a);
    b.swap(b);
    expectRepresentation(a, bLimbs, false);
    expectRepresentation(b, aLimbs, true);

    using std::swap;
    static_assert(noexcept(swap(a, b)));
    swap(a, b);
    expectRepresentation(a, aLimbs, true);
    expectRepresentation(b, bLimbs, false);
}
