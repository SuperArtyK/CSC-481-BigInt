#include <gtest/gtest.h>
#include <array>
#include <random>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathRandom, DomainAndUnitBoundPreserveEngine) {
    std::mt19937_64 generator(12345);
    const auto original = generator;
    EXPECT_THROW((void)bigint::randomBelow(0, generator), std::domain_error);
    EXPECT_THROW((void)bigint::randomBelow(-1, generator), std::domain_error);
    EXPECT_EQ(bigint::randomBelow(1, generator), 0);
    EXPECT_TRUE(generator == original);
}

TEST(BigIntMathRandom, NativeAndMultiLimbBounds) {
    std::mt19937_64 generator(12345);
    const BigInt radix = STORAGE_MASK;
    const BigInt nativeLimit = BigInt(1) << 64;
    const BigInt radixSquared = radix * radix;
    const std::array<BigInt, 11> bounds{
        2, 10, radix - 1, radix, radix + 1,
        nativeLimit - 1, nativeLimit, nativeLimit + 1,
        radixSquared, radixSquared + 1,
        BigInt("10000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001")
    };
    for (const auto& bound : bounds) {
        SCOPED_TRACE(bound.toStringDec());
        for (int i = 0; i < 64; ++i) {
            const BigInt value = bigint::randomBelow(bound, generator);
            EXPECT_TRUE(value.isNormalised());
            EXPECT_GE(value, 0);
            EXPECT_LT(value, bound);
        }
    }
}

TEST(BigIntMathRandom, ReproducibilityAndDifferentEngineTypes) {
    const BigInt bound("1000000000000000000000000000000000001");
    std::mt19937_64 first(42), second(42);
    std::mt19937 narrow(42);
    std::minstd_rand linear(42);
    // Do not depend on a particular standard library's distribution algorithm.
    for (int i = 0; i < 32; ++i) {
        EXPECT_EQ(bigint::randomBelow(bound, first), bigint::randomBelow(bound, second));
        const BigInt a = bigint::randomBelow(bound, narrow);
        const BigInt b = bigint::randomBelow(bound, linear);
        EXPECT_TRUE(a.isNormalised());
        EXPECT_TRUE(b.isNormalised());
        EXPECT_GE(a, 0);
        EXPECT_GE(b, 0);
        EXPECT_LT(a, bound);
        EXPECT_LT(b, bound);
    }
    EXPECT_TRUE(first == second);
}
