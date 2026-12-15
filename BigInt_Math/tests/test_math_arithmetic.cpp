#include <gtest/gtest.h>
#include <numeric>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathArithmetic, SignAndDifference) {
    const BigInt n("123456789012345678901234567890");
    EXPECT_EQ(bigint::abs(-n), n);
    EXPECT_EQ(bigint::abs(n), n);
    EXPECT_EQ(bigint::abs(0), 0);
    EXPECT_EQ(bigint::fdim(-n, n), 0);
    EXPECT_EQ(bigint::fdim(n, -n), BigInt("246913578024691357802469135780"));
    EXPECT_EQ(bigint::fdim(n, n), 0);
    EXPECT_EQ(bigint::copysign(-n, 0), n);
    EXPECT_EQ(bigint::copysign(n, -1), -n);
    EXPECT_EQ(bigint::copysign(-n, -1), -n);
    const BigInt zero = bigint::copysign(0, -1);
    EXPECT_EQ(zero, 0);
    EXPECT_TRUE(zero.isNormalised());
    EXPECT_FALSE(zero.isNegative());
}

TEST(BigIntMathArithmetic, MultiplyAdd) {
    const BigInt a("100000000000000000001");
    const BigInt b("99999999999999999999");
    EXPECT_EQ(bigint::fma(a, b, 1), BigInt("10000000000000000000000000000000000000000"));
    EXPECT_EQ(bigint::fma(-3, 7, 5), -16);
    EXPECT_EQ(bigint::fma(0, a, -b), -b);
}

TEST(BigIntMathArithmetic, MidpointMatchesStandard) {
    for (int a = -16; a <= 16; ++a) {
        for (int b = -16; b <= 16; ++b) {
            SCOPED_TRACE(a);
            SCOPED_TRACE(b);
            EXPECT_EQ(bigint::midpoint(a, b), std::midpoint(a, b));
        }
    }
    const BigInt n("999999999999999999999999999999999999999999999999999999");
    EXPECT_EQ(bigint::midpoint(n, n - 1), n);
    EXPECT_EQ(bigint::midpoint(n - 1, n), n - 1);
    EXPECT_EQ(bigint::midpoint(-n, n), 0);
    EXPECT_EQ(bigint::midpoint(-n, n - 1), -1);
    EXPECT_EQ(bigint::midpoint(n - 1, -n), 0);
}

TEST(BigIntMathArithmetic, IntegerLerp) {
    for (int a = -4; a <= 4; ++a) {
        for (int b = -4; b <= 4; ++b) {
            for (int t = -3; t <= 3; ++t) {
                SCOPED_TRACE(a);
                SCOPED_TRACE(b);
                SCOPED_TRACE(t);
                EXPECT_EQ(bigint::lerp(a, b, t), (1 - t) * a + t * b);
            }
        }
    }
    const BigInt n("1000000000000000000000000000000");
    EXPECT_EQ(bigint::lerp(-n, n, 2), BigInt("3000000000000000000000000000000"));
    EXPECT_EQ(bigint::lerp(n, n, n), n);
    // Floating-point arguments follow Core's conversion-before-evaluation contract.
    EXPECT_EQ(bigint::lerp(10, 20, 0.5), 10);
}
