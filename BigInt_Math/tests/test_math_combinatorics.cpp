#include <gtest/gtest.h>
#include <array>
#include <cstdint>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathCombinatorics, FactorialReferenceValue) {
    const BigInt expected("30414093201713378043612608166064768844377641568960512000000000000");
    EXPECT_EQ(bigint::factorial(50), expected);
    EXPECT_EQ(bigint::gamma(51), expected);
    EXPECT_EQ(bigint::tgamma(51), expected);
    EXPECT_THROW((void)bigint::tgamma(0), std::domain_error);
    EXPECT_THROW((void)bigint::tgamma(-5), std::domain_error);
}

TEST(BigIntMathCombinatorics, BinomialMatchesPascalTriangle) {
    std::array<std::uint64_t, 33> row{};
    row[0] = 1;
    for (int n = 0; n <= 32; ++n) {
        for (int k = 0; k <= n; ++k) {
            SCOPED_TRACE(n);
            SCOPED_TRACE(k);
            EXPECT_EQ(bigint::binomial(n, k), row[k]);
        }
        EXPECT_EQ(bigint::binomial(n, n + 1), 0);
        if (n < 32) {
            for (int k = n + 1; k > 0; --k) {
                row[k] += row[k - 1];
            }
        }
    }
}

TEST(BigIntMathCombinatorics, LargeBinomialAndDomain) {
    EXPECT_EQ(bigint::binomial(100, 50), BigInt("100891344545564193334812497256"));
    const BigInt n("1000000000000000000000000000007");
    const BigInt expected("166666666666666666666666666669666666666666666666666666666684500000000000000000000000000035");
    EXPECT_EQ(bigint::binomial(n, 3), expected);
    EXPECT_EQ(bigint::binomial(n, n - 3), expected);
    EXPECT_EQ(bigint::binomial(n, 0), 1);
    EXPECT_EQ(bigint::binomial(n, n), 1);
    EXPECT_EQ(bigint::binomial(n, n + 1), 0);
    EXPECT_THROW((void)bigint::binomial(-1, 0), std::domain_error);
    EXPECT_THROW((void)bigint::binomial(1, -1), std::domain_error);
}
