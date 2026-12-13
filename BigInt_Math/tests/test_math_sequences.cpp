#include <gtest/gtest.h>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathSequences, FibonacciPairDomain) {
    EXPECT_THROW((void)bigint::fibonacciPair(-1), std::domain_error);
    EXPECT_THROW((void)bigint::fibonacciPair(-2), std::domain_error);
    EXPECT_THROW((void)bigint::fibonacciPair(BigInt("-100000000000000000000")),
                 std::domain_error);

    const auto zero = bigint::fibonacciPair(0);
    EXPECT_EQ(zero.current, 0);
    EXPECT_EQ(zero.previous, 1);

    const auto one = bigint::fibonacciPair(1);
    EXPECT_EQ(one.current, 1);
    EXPECT_EQ(one.previous, 0);

    const auto ten = bigint::fibonacciPair(10);
    EXPECT_EQ(ten.current, 55);
    EXPECT_EQ(ten.previous, 34);
}

TEST(BigIntMathSequences, SignedIndicesRemainSupported) {
    EXPECT_EQ(bigint::fibonacci(-1), 1);
    EXPECT_EQ(bigint::fibonacci(-2), -1);
    EXPECT_EQ(bigint::fibonacci(-10), -55);
    EXPECT_EQ(bigint::lucas(-1), -1);
    EXPECT_EQ(bigint::lucas(-2), 3);
    EXPECT_EQ(bigint::lucas(-5), -11);
}
