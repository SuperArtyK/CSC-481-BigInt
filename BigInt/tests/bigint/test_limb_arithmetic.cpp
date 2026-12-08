#include <gtest/gtest.h>

#include "bigint/limb_arithmetic.hpp"

static_assert(noexcept(bigint::multiplyLimbs(0, 0)));
static_assert(bigint::multiplyLimbs(STORAGE_MAX, STORAGE_MAX).low == 1);
static_assert(bigint::multiplyLimbs(STORAGE_MAX, STORAGE_MAX).high == STORAGE_MAX - 1);

TEST(BigintLimbArithmetic, ExactTwoLimbProducts) {
	struct Case { limb_t lhs, rhs, low, high; };
	// Independent expected limbs calculated using Python arbitrary-precision integers.
	const Case cases[]{
		{0ULL, 999999999999999999ULL, 0ULL, 0ULL},
		{1ULL, 999999999999999999ULL, 999999999999999999ULL, 0ULL},
		{999999999ULL, 999999999ULL, 999999998000000001ULL, 0ULL},
		{999999999ULL, 1000000000ULL, 999999999000000000ULL, 0ULL},
		{1000000000ULL, 1000000000ULL, 0ULL, 1ULL},
		{1000000001ULL, 999999999ULL, 999999999999999999ULL, 0ULL},
		{1000000001ULL, 1000000001ULL, 2000000001ULL, 1ULL},
		{999999999999999999ULL, 999999999999999999ULL, 1ULL, 999999999999999998ULL},
		{999999999999999999ULL, 999999999999999998ULL, 2ULL, 999999999999999997ULL},
		{999999999999999999ULL, 1000000001ULL, 999999998999999999ULL, 1000000000ULL},
		{123456789012345678ULL, 987654321098765432ULL, 322511812221002896ULL, 121932631137021794ULL},
		{100000000000000001ULL, 900000000000000009ULL, 800000000000000009ULL, 90000000000000001ULL},
	};
	for (const auto& c : cases) {
		SCOPED_TRACE(::testing::Message() << "lhs: " << c.lhs << ", rhs: " << c.rhs);
		const auto direct = bigint::multiplyLimbs(c.lhs, c.rhs);
		const auto reversed = bigint::multiplyLimbs(c.rhs, c.lhs);
		EXPECT_EQ(direct.low, c.low);
		EXPECT_EQ(direct.high, c.high);
		EXPECT_EQ(reversed.low, c.low);
		EXPECT_EQ(reversed.high, c.high);
		EXPECT_LE(direct.low, STORAGE_MAX);
		EXPECT_LE(direct.high, STORAGE_MAX);
	}
}
