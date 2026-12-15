#include <gtest/gtest.h>
#include <numeric>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathNumberTheory, GcdLcmAndBezout) {
    for (int a = -10; a <= 10; ++a) {
        for (int b = -10; b <= 10; ++b) {
            SCOPED_TRACE(a);
            SCOPED_TRACE(b);
            const int g = std::gcd(a, b);
            EXPECT_EQ(bigint::gcd(a, b), g);
            EXPECT_EQ(bigint::lcm(a, b), std::lcm(a, b));
            EXPECT_EQ(bigint::isCoprime(a, b), g == 1);
            const auto result = bigint::extendedGcd(a, b);
            EXPECT_EQ(result.gcd, g);
            EXPECT_EQ(BigInt(a) * result.x + BigInt(b) * result.y, g);
        }
    }
    const auto zero = bigint::extendedGcd(0, 0);
    EXPECT_EQ(zero.gcd, 0);
    EXPECT_EQ(zero.x, 0);
    EXPECT_EQ(zero.y, 0);
}

TEST(BigIntMathNumberTheory, LargeGcdLcmAndBezout) {
    const BigInt a("123456789012345678901234567890123456789");
    const BigInt b("98765432109876543210987654321098765431");
    EXPECT_EQ(bigint::gcd(a, b), 1);
    EXPECT_TRUE(bigint::isCoprime(a, b));
    EXPECT_EQ(bigint::lcm(-a, b), BigInt("12193263113702179522618503273386678859312909618620042676540879439121975461059"));
    const BigInt common("1000000000000000000000000000000000000");
    const auto result = bigint::extendedGcd(-a * common, b * common);
    EXPECT_EQ(result.gcd, common);
    EXPECT_EQ((-a * common) * result.x + (b * common) * result.y, common);
}

TEST(BigIntMathNumberTheory, Jacobi) {
    // Known symbols for prime and composite odd moduli.
    EXPECT_EQ(bigint::jacobi(2, 3), -1);
    EXPECT_EQ(bigint::jacobi(2, 5), -1);
    EXPECT_EQ(bigint::jacobi(2, 7), 1);
    EXPECT_EQ(bigint::jacobi(3, 7), -1);
    EXPECT_EQ(bigint::jacobi(5, 9), 1); // Jacobi need not imply quadratic residuosity.
    EXPECT_EQ(bigint::jacobi(6, 9), 0);
    EXPECT_EQ(bigint::jacobi(-1, 7), -1);
    EXPECT_EQ(bigint::jacobi(0, 9), 0);
    EXPECT_EQ(bigint::jacobi(0, 1), 1);
    EXPECT_EQ(bigint::jacobi(2, 1), 1);
    const BigInt p("170141183460469231731687303715884105727"); // 2^127 - 1, prime.
    const BigInt a("123456789012345678901234567890");
    // Independently calculated using Euler's criterion for this prime modulus.
    EXPECT_EQ(bigint::jacobi(a, p), 1);
    EXPECT_EQ(bigint::jacobi(-a, p), -1);
    EXPECT_EQ(bigint::jacobi(BigInt("1000000000000000000000000000000000000"), 7), 1);
    EXPECT_THROW((void)bigint::jacobi(1, 0), std::domain_error);
    EXPECT_THROW((void)bigint::jacobi(1, -3), std::domain_error);
    EXPECT_THROW((void)bigint::jacobi(1, 4), std::domain_error);
}
