#include <gtest/gtest.h>
#include <stdexcept>
#include "bigint/bigint_math.hpp"
#include "../src/bigint/bigint_math_detail.hpp"

TEST(BigIntMathFactorial, ValuesAndDomain) {
    EXPECT_EQ(bigint::factorial(0), 1);
    EXPECT_EQ(bigint::factorial(1), 1);
    EXPECT_EQ(bigint::factorial(5), 120);
    EXPECT_EQ(bigint::factorial(20), BigInt("2432902008176640000"));
    EXPECT_EQ(bigint::factorial(25), BigInt("15511210043330985984000000"));
    EXPECT_THROW((void)bigint::factorial(-1), std::domain_error);
    EXPECT_EQ(bigint::gamma(26), bigint::factorial(25));
    EXPECT_EQ(bigint::tgamma(26), bigint::factorial(25));
}

TEST(BigIntMathFactorial, ConservativeCapacityBound) {
    // Synthetic limits: test the bound, not the platform's allocator.
    EXPECT_FALSE(bigint::detail::factorialExceedsCapacity(9, 1));
    EXPECT_FALSE(bigint::detail::factorialExceedsCapacity(26, 1));
    EXPECT_TRUE(bigint::detail::factorialExceedsCapacity(27, 1));
    EXPECT_FALSE(bigint::detail::factorialExceedsCapacity(44, 2));
    EXPECT_TRUE(bigint::detail::factorialExceedsCapacity(45, 2));
    // At 100, the contribution from 10^2 begins.
    EXPECT_FALSE(bigint::detail::factorialExceedsCapacity(107, 6));
    EXPECT_TRUE(bigint::detail::factorialExceedsCapacity(108, 6));
}

TEST(BigIntMathFactorial, ImpossibleResultCapacity) {
    // The first contribution n - 9 alone exceeds the digit budget.
    BigInt impossible = BigInt(0).getMaxLimbCount();
    impossible *= LIMB_DIGITS;
    impossible += 10;

    EXPECT_THROW((void)bigint::factorial(impossible), std::length_error);
    EXPECT_THROW((void)bigint::gamma(impossible + 1), std::length_error);
    EXPECT_THROW((void)bigint::tgamma(impossible + 1), std::length_error);
}
