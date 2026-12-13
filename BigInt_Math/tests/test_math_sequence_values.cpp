#include <gtest/gtest.h>
#include <cstdint>
#include "bigint/bigint_math.hpp"

TEST(BigIntMathSequenceValues, MatchesIterativeNativeRecurrence) {
    std::uint64_t current = 0;
    std::uint64_t previous = 1;
    for (int n = 0; n <= 60; ++n) {
        SCOPED_TRACE(n);
        const auto pair = bigint::fibonacciPair(n);
        EXPECT_EQ(pair.current, current);
        EXPECT_EQ(pair.previous, previous);
        EXPECT_EQ(bigint::fibonacci(n), current);
        EXPECT_EQ(bigint::lucas(n), current + 2 * previous);
        const BigInt signedFib = n % 2 == 0 ? -BigInt(current) : BigInt(current);
        const BigInt signedLucas = n % 2 == 0 ? BigInt(current + 2 * previous) : -BigInt(current + 2 * previous);
        EXPECT_EQ(bigint::fibonacci(-n), signedFib);
        EXPECT_EQ(bigint::lucas(-n), signedLucas);
        const auto next = current + previous;
        previous = current;
        current = next;
    }
}

TEST(BigIntMathSequenceValues, MultiLimbReferenceValues) {
    const auto pair = bigint::fibonacciPair(100);
    EXPECT_EQ(pair.current, BigInt("354224848179261915075"));
    EXPECT_EQ(pair.previous, BigInt("218922995834555169026"));
    EXPECT_EQ(bigint::fibonacci(-100), -pair.current);
    EXPECT_EQ(bigint::fibonacci(101), BigInt("573147844013817084101"));
    EXPECT_EQ(bigint::lucas(100), BigInt("792070839848372253127"));
    EXPECT_EQ(bigint::lucas(-101), BigInt("-1281597540372340914251"));
    EXPECT_EQ(bigint::fibonacci(500), BigInt("139423224561697880139724382870407283950070256587697307264108962948325571622863290691557658876222521294125"));
}
