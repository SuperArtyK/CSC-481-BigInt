#include <cmath>
#include <limits>
#include <string>

#include "test_helpers.hpp"

using bigint_test::Inspector;
using bigint_test::expectRepresentation;

TEST(BigintDecimalFormatting, LeadingAndInteriorZeroPadding) {
    const BigInt value("123000000000000000456000000000000000789");
    const auto limbs = Inspector::getLimbs(value);
    EXPECT_EQ(value.toStringDec(), "123000000000000000456000000000000000789");
    EXPECT_EQ((-value).toStringDec(), "-123000000000000000456000000000000000789");

    // A prefix can stop inside padding or inside the digits of a limb.
    EXPECT_EQ(value.toStringSci(1), "1e+38");
    EXPECT_EQ(value.toStringSci(4, true), "1.230e+38");
    EXPECT_EQ(value.toStringSci(19, true), "1.230000000000000005e+38");
    EXPECT_EQ(value.toStringSci(20, true), "1.2300000000000000046e+38");
    EXPECT_EQ(value.toStringSci(21, true), "1.23000000000000000456e+38");
    EXPECT_EQ((-value).toStringSci(20, true), "-1.2300000000000000046e+38");
    expectRepresentation(value, limbs, false);
}

TEST(BigintDecimalFormatting, ZeroLimbsAndRoundingCarry) {
    const BigInt zeroLimbs("1000000000000000000000000000000000001");
    EXPECT_EQ(zeroLimbs.toStringDec(), "1000000000000000000000000000000000001");
    EXPECT_EQ(zeroLimbs.toStringSci(20), "1e+36");
    EXPECT_EQ(zeroLimbs.toStringSci(20, true), "1.0000000000000000000e+36");

    const BigInt carry("999999999999999999500000000000000000");
    EXPECT_EQ(carry.toStringSci(18), "1e+36");
    EXPECT_EQ(carry.toStringSci(18, true), "1.00000000000000000e+36");
    EXPECT_EQ((-carry).toStringSci(18), "-1e+36");

    EXPECT_EQ(BigInt(0).toStringDec(), "0");
    EXPECT_EQ(BigInt(0).toStringSci(4), "0.000e+0");
    EXPECT_EQ(BigInt(0).toStringSci(4, true), "0.000e+0");
}

TEST(BigintDecimalFormatting, BoundedScientificPrefix) {
    const std::string text = "12345" + std::string(1800, '0') + "9";
    const BigInt value(text);
    EXPECT_EQ(value.toStringDec(), text);
    EXPECT_EQ(value.toStringSci(4), "1.235e+1805");
    EXPECT_EQ(value.toStringSci(8, true), "1.2345000e+1805");
}

TEST(BigintDecimalFormatting, FloatingPointMultiLimbMagnitude) {
    if constexpr (std::numeric_limits<double>::radix == 2 &&
                  std::numeric_limits<double>::digits >= 53 &&
                  std::numeric_limits<double>::max_exponent > 60) {
        const BigInt power("1152921504606846976"); // 2^60
        const double expected = std::ldexp(1.0, 60);
        const auto rounded = power.toFloat<double>();
        const auto exact = power.toFloatExact<double>();
        ASSERT_TRUE(rounded.has_value());
        ASSERT_TRUE(exact.has_value());
        EXPECT_EQ(*rounded, expected);
        EXPECT_EQ(*exact, expected);

        const BigInt padded("1000000000000000000");
        const auto paddedResult = padded.toFloatExact<double>();
        ASSERT_TRUE(paddedResult.has_value());
        EXPECT_EQ(*paddedResult, 1e18);
        const auto negative = (-padded).toFloatExact<double>();
        ASSERT_TRUE(negative.has_value());
        EXPECT_EQ(*negative, -1e18);
    }
}
