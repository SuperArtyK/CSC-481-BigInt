#include <gtest/gtest.h>
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathBinary, MatchesNativeBitOperations) {
    for (std::uint64_t n = 0; n <= 1024; ++n) {
        SCOPED_TRACE(n);
        EXPECT_EQ(bigint::isPowerOfTwo(n), std::has_single_bit(n));
        EXPECT_EQ(bigint::bitWidth(n), std::bit_width(n));
        EXPECT_EQ(bigint::bitFloor(n), std::bit_floor(n));
        EXPECT_EQ(bigint::bitCeil(n), std::bit_ceil(n));
        EXPECT_EQ(bigint::popcount(n), std::popcount(n));
        EXPECT_EQ(bigint::countrOne(n), std::countr_one(n));
        if (n != 0) {
            EXPECT_EQ(bigint::countrZero(n), std::countr_zero(n));
        }
    }
}

TEST(BigIntMathBinary, DomainAndZeroConventions) {
    EXPECT_FALSE(bigint::isPowerOfTwo(0));
    EXPECT_FALSE(bigint::isPowerOfTwo(-2));
    EXPECT_EQ(bigint::bitWidth(0), 0);
    EXPECT_EQ(bigint::bitFloor(0), 0);
    EXPECT_EQ(bigint::bitCeil(0), 1);
    EXPECT_EQ(bigint::popcount(0), 0);
    EXPECT_EQ(bigint::countrOne(0), 0);
    EXPECT_THROW((void)bigint::countrZero(0), std::domain_error);
    EXPECT_THROW((void)bigint::bitWidth(-1), std::domain_error);
    EXPECT_THROW((void)bigint::bitFloor(-1), std::domain_error);
    EXPECT_THROW((void)bigint::bitCeil(-1), std::domain_error);
    EXPECT_THROW((void)bigint::popcount(-1), std::domain_error);
    EXPECT_THROW((void)bigint::countrZero(-1), std::domain_error);
    EXPECT_THROW((void)bigint::countrOne(-1), std::domain_error);
}

TEST(BigIntMathBinary, NativeWidthBoundary) {
    constexpr auto max = std::numeric_limits<std::uintmax_t>::max();
    constexpr auto bits = std::numeric_limits<std::uintmax_t>::digits;
    const BigInt p = BigInt(max) + 1;
    EXPECT_EQ(bigint::bitWidth(p - 1), bits);
    EXPECT_EQ(bigint::bitWidth(p), bits + 1);
    EXPECT_EQ(bigint::bitFloor(p - 1), p / 2);
    EXPECT_EQ(bigint::bitCeil(p - 1), p);
    EXPECT_EQ(bigint::bitCeil(p + 1), p * 2);
    EXPECT_EQ(bigint::popcount(p - 1), bits);
    EXPECT_EQ(bigint::countrOne(p - 1), bits);
    EXPECT_EQ(bigint::countrZero(p), bits);
    EXPECT_TRUE(bigint::isPowerOfTwo(p));
}

TEST(BigIntMathBinary, MultiLimbAndChunkBoundaries) {
    // Powers independently constructed using Core shifts, not Math utilities.
    for (int k : {17, 18, 19, 35, 36, 37, 63, 64, 65, 127, 128, 129, 257, 1000}) {
        SCOPED_TRACE(k);
        const BigInt p = BigInt(1) << k;
        EXPECT_TRUE(bigint::isPowerOfTwo(p));
        EXPECT_FALSE(bigint::isPowerOfTwo(p - 1));
        EXPECT_FALSE(bigint::isPowerOfTwo(p + 1));
        EXPECT_EQ(bigint::bitWidth(p - 1), k);
        EXPECT_EQ(bigint::bitWidth(p), k + 1);
        EXPECT_EQ(bigint::bitFloor(p + 1), p);
        EXPECT_EQ(bigint::bitCeil(p), p);
        EXPECT_EQ(bigint::bitCeil(p + 1), p * 2);
        EXPECT_EQ(bigint::popcount(p), 1);
        EXPECT_EQ(bigint::popcount(p - 1), k);
        EXPECT_EQ(bigint::popcount(p + 1), 2);
        EXPECT_EQ(bigint::countrOne(p - 1), k);
        EXPECT_EQ(bigint::countrZero(p * 3), k);
        EXPECT_EQ(bigint::countrOne(p * 3 - 1), k);
    }
    const BigInt decimalPower("1000000000000000000000000000000000000000000000000000000"); // 10^54
    EXPECT_EQ(bigint::countrZero(decimalPower), 54);
    EXPECT_EQ(bigint::bitWidth(decimalPower), 180);
    EXPECT_FALSE(bigint::isPowerOfTwo(decimalPower));
}
