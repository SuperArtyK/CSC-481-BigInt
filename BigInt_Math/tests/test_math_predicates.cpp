#include <gtest/gtest.h>
#include <set>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathPredicates, SmallValuesAgainstEnumeration) {
    std::set<int> squares{0, 1};
    std::set<int> cubes{0, 1, -1};
    std::set<int> powers{0, 1, -1};
    for (int base = 2; base <= 16; ++base) {
        squares.insert(base * base);
        cubes.insert(base * base * base);
        cubes.insert(-base * base * base);
        int value = base * base;
        int order = 2;
        while (value <= 256) {
            powers.insert(value);
            if (order % 2 != 0) {
                powers.insert(-value);
            }
            value *= base;
            ++order;
        }
    }
    for (int n = -128; n <= 128; ++n) {
        SCOPED_TRACE(n);
        EXPECT_EQ(bigint::isPerfectSquare(n), squares.contains(n));
        EXPECT_EQ(bigint::isPerfectCube(n), cubes.contains(n));
        EXPECT_EQ(bigint::isPerfectPower(n), powers.contains(n));
        EXPECT_EQ(bigint::isPerfectPower(n, 2), squares.contains(n));
        EXPECT_EQ(bigint::isPerfectPower(n, 3), cubes.contains(n));
    }
}

TEST(BigIntMathPredicates, FixedOrderAndSignedDomains) {
    EXPECT_TRUE(bigint::isPerfectPower(0, 4));
    EXPECT_TRUE(bigint::isPerfectPower(1, 4));
    EXPECT_TRUE(bigint::isPerfectPower(-1, 5));
    EXPECT_FALSE(bigint::isPerfectPower(-1, 4));
    EXPECT_FALSE(bigint::isPerfectPower(-16));
    EXPECT_TRUE(bigint::isPerfectPower(-64));
    EXPECT_TRUE(bigint::isPerfectPower(177147, 11));
    EXPECT_TRUE(bigint::isPerfectPower(-177147));
    EXPECT_FALSE(bigint::isPerfectPower(2, BigInt("1000000000000000000000000000000000")));
    EXPECT_THROW((void)bigint::isPerfectPower(0, 0), std::domain_error);
    EXPECT_THROW((void)bigint::isPerfectPower(8, 1), std::domain_error);
    EXPECT_THROW((void)bigint::isPerfectPower(8, -3), std::domain_error);
}

TEST(BigIntMathPredicates, MultiLimbPerfectPowers) {
    const BigInt square("152415787532388367501905199875019052100");
    const BigInt cube("1881676372353657772490265749424677022198701224860897069000");
    EXPECT_TRUE(bigint::isPerfectSquare(square));
    EXPECT_FALSE(bigint::isPerfectSquare(square - 1));
    EXPECT_FALSE(bigint::isPerfectSquare(square + 1));
    EXPECT_TRUE(bigint::isPerfectCube(cube));
    EXPECT_TRUE(bigint::isPerfectCube(-cube));
    EXPECT_FALSE(bigint::isPerfectCube(cube - 1));
    EXPECT_FALSE(bigint::isPerfectCube(-cube - 1));
    EXPECT_TRUE(bigint::isPerfectPower(square));
    EXPECT_TRUE(bigint::isPerfectPower(-cube));
    const BigInt power("1798465042647412146620280340569649349251249"); // 7^50
    EXPECT_TRUE(bigint::isPerfectPower(power, 50));
    EXPECT_FALSE(bigint::isPerfectPower(power + 1, 50));
    EXPECT_TRUE(bigint::isPerfectPower(power));
    EXPECT_TRUE(bigint::isPerfectPower(BigInt("1000000000000000000000000000000000000000000000000000000")));
}
