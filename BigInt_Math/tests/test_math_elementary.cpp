#include <gtest/gtest.h>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathElementary, PowersAndDomains) {
    EXPECT_EQ(bigint::pow(0, 0), 1);
    EXPECT_EQ(bigint::pow(0, 4), 0);
    EXPECT_EQ(bigint::pow(-1, -3), -1);
    EXPECT_EQ(bigint::pow(-1, -4), 1);
    EXPECT_EQ(bigint::pow(1, -100), 1);
    EXPECT_EQ(bigint::pow(-2, -3), 0);
    EXPECT_EQ(bigint::pow(-2, 11), -2048);
    EXPECT_EQ(bigint::pow(-2, 12), 4096);
    EXPECT_EQ(bigint::pow(3, 100), BigInt("515377520732011331036461129765621272702107522001"));
    EXPECT_THROW((void)bigint::pow(0, -1), std::domain_error);
}

TEST(BigIntMathElementary, BoundedPowers) {
    const auto exact = bigint::powBounded(3, 5, 243);
    ASSERT_TRUE(exact.has_value());
    EXPECT_EQ(*exact, 243);
    EXPECT_FALSE(bigint::powBounded(3, 5, 242).has_value());
    const auto zero = bigint::powBounded(0, 4, 0);
    ASSERT_TRUE(zero.has_value());
    EXPECT_EQ(*zero, 0);
    const auto unit = bigint::powBounded(0, 0, 1);
    ASSERT_TRUE(unit.has_value());
    EXPECT_EQ(*unit, 1);
    EXPECT_FALSE(bigint::powBounded(0, 0, 0).has_value());
    const BigInt huge("100000000000000000000000000000000000000");
    EXPECT_FALSE(bigint::powBounded(2, huge, 100).has_value());
    const BigInt p("515377520732011331036461129765621272702107522001");
    const auto large = bigint::powBounded(3, 100, p);
    ASSERT_TRUE(large.has_value());
    EXPECT_EQ(*large, p);
    EXPECT_FALSE(bigint::powBounded(3, 100, p - 1).has_value());
    EXPECT_THROW((void)bigint::powBounded(-1, 2, 10), std::domain_error);
    EXPECT_THROW((void)bigint::powBounded(2, -1, 10), std::domain_error);
    EXPECT_THROW((void)bigint::powBounded(2, 1, -1), std::domain_error);
}

TEST(BigIntMathElementary, DecimalAndBinaryExponentiation) {
    EXPECT_EQ(bigint::exp2(-1), 0);
    EXPECT_EQ(bigint::exp2(0), 1);
    EXPECT_EQ(bigint::exp2(64), BigInt("18446744073709551616"));
    EXPECT_EQ(bigint::exp2(128), BigInt("340282366920938463463374607431768211456"));
    EXPECT_EQ(bigint::exp10(-1), 0);
    EXPECT_EQ(bigint::exp10(0), 1);
    EXPECT_EQ(bigint::exp10(17), BigInt("100000000000000000"));
    EXPECT_EQ(bigint::exp10(18), BigInt("1000000000000000000"));
    EXPECT_EQ(bigint::exp10(19), BigInt("10000000000000000000"));
    EXPECT_EQ(bigint::exp10(36), BigInt("1000000000000000000000000000000000000"));
    const BigInt impossible = BigInt(BigInt(0).getMaxLimbCount()) * LIMB_DIGITS;
    EXPECT_THROW((void)bigint::exp10(impossible), std::length_error);
}

TEST(BigIntMathElementary, ExactAndInexactRoots) {
    EXPECT_EQ(bigint::sqrt(0), 0);
    EXPECT_EQ(bigint::sqrt(1), 1);
    EXPECT_EQ(bigint::sqrt(15), 3);
    EXPECT_EQ(bigint::sqrt(16), 4);
    EXPECT_EQ(bigint::sqrt(17), 4);
    EXPECT_EQ(bigint::cbrt(-28), -3);
    EXPECT_EQ(bigint::cbrt(-26), -2);
    EXPECT_EQ(bigint::root(-123, 1), -123);
    EXPECT_EQ(bigint::root(0, 3), 0);
    EXPECT_EQ(bigint::root(8, 100000), 1);
    EXPECT_THROW((void)bigint::sqrt(-1), std::domain_error);
    EXPECT_THROW((void)bigint::root(-16, 2), std::domain_error);
    EXPECT_THROW((void)bigint::root(2, 0), std::domain_error);
    const BigInt base("12345678901234567890");
    const BigInt cube("1881676372353657772490265749424677022198701224860897069000");
    const BigInt fifth("286797186173370403767041767776920429666954333495933335798264659838306817363852838672048294900000");
    EXPECT_EQ(bigint::cbrt(cube - 1), base - 1);
    EXPECT_EQ(bigint::cbrt(cube), base);
    EXPECT_EQ(bigint::cbrt(-cube - 1), -base);
    EXPECT_EQ(bigint::root(fifth - 1, 5), base - 1);
    EXPECT_EQ(bigint::root(fifth, 5), base);
    EXPECT_EQ(bigint::root(fifth + 1, 5), base);
    EXPECT_EQ(bigint::root(-fifth, 5), -base);
}

TEST(BigIntMathElementary, IntegerLogarithms) {
    EXPECT_EQ(bigint::log(1, 2), 0);
    EXPECT_EQ(bigint::log(6, 7), 0);
    EXPECT_EQ(bigint::log(49, 7), 2);
    const BigInt p("1798465042647412146620280340569649349251249");
    EXPECT_EQ(bigint::log(p - 1, 7), 49);
    EXPECT_EQ(bigint::log(p, 7), 50);
    EXPECT_EQ(bigint::log(p + 1, 7), 50);
    const BigInt two64("18446744073709551616");
    EXPECT_EQ(bigint::log2(two64 - 1), 63);
    EXPECT_EQ(bigint::log2(two64), 64);
    const BigInt ten36("1000000000000000000000000000000000000");
    EXPECT_EQ(bigint::log10(ten36 - 1), 35);
    EXPECT_EQ(bigint::log10(ten36), 36);
    EXPECT_EQ(bigint::log(ten36, 10), 36);
    EXPECT_THROW((void)bigint::log(0, 2), std::domain_error);
    EXPECT_THROW((void)bigint::log(-1, 2), std::domain_error);
    EXPECT_THROW((void)bigint::log(10, 1), std::domain_error);
    EXPECT_THROW((void)bigint::log(10, 0), std::domain_error);
    EXPECT_THROW((void)bigint::log(10, -2), std::domain_error);
    EXPECT_THROW((void)bigint::log2(0), std::domain_error);
    EXPECT_THROW((void)bigint::log10(-1), std::domain_error);
}

TEST(BigIntMathElementary, Hypotenuse) {
    EXPECT_EQ(bigint::hypot(-3, 4), 5);
    EXPECT_EQ(bigint::hypot(0, -7), 7);
    EXPECT_EQ(bigint::hypot(1, 1), 1);
    EXPECT_EQ(bigint::hypot(0, 0), 0);
    EXPECT_EQ(bigint::hypot(2, 1, 2), 3); // Nested truncating hypot would give 2.
    EXPECT_EQ(bigint::hypot(-2, -3, 6), 7);
    EXPECT_EQ(bigint::hypot(0, -3, 4), 5);
    EXPECT_EQ(bigint::hypot(0, 0, 0), 0);
    const BigInt a("123456789012345678901234567890");
    const BigInt b("98765432109876543210987654321");
    EXPECT_EQ(bigint::hypot(a, b), BigInt("158101832162342347968532376076"));
}
