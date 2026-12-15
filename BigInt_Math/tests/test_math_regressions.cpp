#include <gtest/gtest.h>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathRegressions, Gamma) {
    EXPECT_EQ(bigint::gamma(1), 1);
    EXPECT_EQ(bigint::gamma(2), 1);
    EXPECT_EQ(bigint::gamma(5), 24);
    EXPECT_THROW((void)bigint::gamma(0), std::domain_error);
    EXPECT_THROW((void)bigint::gamma(-1), std::domain_error);
}

TEST(BigIntMathRegressions, SignedRoots) {
    EXPECT_EQ(bigint::cbrt(-27), -3);
    EXPECT_EQ(bigint::cbrt(-26), -2);
    EXPECT_EQ(bigint::root(-243, 5), -3);
    EXPECT_EQ(bigint::root(-244, 5), -3);
    EXPECT_EQ(bigint::root(-1, 5), -1);
    EXPECT_THROW((void)bigint::root(-16, 4), std::domain_error);
}

TEST(BigIntMathRegressions, ReciprocalRoots) {
    EXPECT_EQ(bigint::root(16, -2), 0);
    EXPECT_EQ(bigint::root(-27, -3), 0);
    EXPECT_EQ(bigint::root(1, -2), 1);
    EXPECT_EQ(bigint::root(-1, -3), -1);
    EXPECT_THROW((void)bigint::root(-1, -2), std::domain_error);
    EXPECT_THROW((void)bigint::root(-8, -2), std::domain_error);
    EXPECT_THROW((void)bigint::root(0, -2), std::domain_error);
    EXPECT_THROW((void)bigint::root(1, 0), std::domain_error);
}

TEST(BigIntMathRegressions, LargeRootOrder) {
    const BigInt order("100000000000000000000");
    EXPECT_EQ(bigint::root(2, order), 1);
    EXPECT_EQ(bigint::root(-2, order + 1), -1);
}

TEST(BigIntMathRegressions, PowerAndLogarithm) {
    EXPECT_EQ(bigint::pow(5, 0), 1);
    EXPECT_EQ(bigint::pow(2, 10), 1024);
    EXPECT_EQ(bigint::log10(1000), 3);
}

TEST(BigIntMathRegressions, SignedRemainder) {
    EXPECT_EQ(BigInt(-5) % 2, -1);
    EXPECT_EQ(BigInt(-4) % 2, 0);
    EXPECT_EQ(BigInt(5) % 2, 1);
    EXPECT_EQ(BigInt(-5) % -2, -1);
    BigInt value = -5;
    value %= 2;
    EXPECT_EQ(value, -1);
}
