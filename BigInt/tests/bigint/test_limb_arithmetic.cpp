#include <gtest/gtest.h>

#include <limits>
#include <random>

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


namespace {

// Independent one-bit reference operations. Doubling a limb and adding
// a bit fits in limb_t; no radix/factor decomposition is used here.
static_assert(STORAGE_MAX <= (std::numeric_limits<limb_t>::max() - 1) / 2);

bigint::LimbShiftResult referenceLeft(limb_t limb, unsigned int bits, limb_t carry) {
    limb_t high = 0;
    for (unsigned int i = 0; i < bits; ++i) {
        const limb_t doubled = limb + limb;
        high = high + high + (doubled >= STORAGE_MASK ? 1 : 0);
        limb = doubled % STORAGE_MASK;
    }
    const limb_t sum = limb + carry;
    return {sum % STORAGE_MASK, high + sum / STORAGE_MASK};
}

bigint::LimbShiftResult referenceRight(limb_t limb, unsigned int bits, limb_t carry) {
    limb_t remainder = 0;
    limb_t weight = 1;
    for (unsigned int i = 0; i < bits; ++i) {
        remainder += (limb % 2) * weight;
        limb = (limb + (carry % 2) * STORAGE_MASK) / 2;
        carry /= 2;
        weight *= 2;
    }
    return {limb, remainder};
}

void expectShiftPrimitives(limb_t limb, unsigned int bits, limb_t carry) {
    SCOPED_TRACE(::testing::Message() << "limb: " << limb << ", bits: " << bits
                                     << ", carry: " << carry);
    const limb_t factor = limb_t{1} << bits;
    const auto left = bigint::shiftLimbLeft(limb, bits, carry);
    const auto right = bigint::shiftLimbRight(limb, bits, carry);
    const auto expectedLeft = referenceLeft(limb, bits, carry);
    const auto expectedRight = referenceRight(limb, bits, carry);
    EXPECT_EQ(left.limb, expectedLeft.limb);
    EXPECT_EQ(left.carry, expectedLeft.carry);
    EXPECT_EQ(right.limb, expectedRight.limb);
    EXPECT_EQ(right.carry, expectedRight.carry);
    EXPECT_LE(left.limb, STORAGE_MAX);
    EXPECT_LE(right.limb, STORAGE_MAX);
    EXPECT_LT(left.carry, factor);
    EXPECT_LT(right.carry, factor);

    const auto restored = bigint::shiftLimbRight(left.limb, bits, left.carry);
    EXPECT_EQ(restored.limb, limb);
    EXPECT_EQ(restored.carry, carry);
    const auto restoredPair = bigint::shiftLimbLeft(right.limb, bits, right.carry);
    EXPECT_EQ(restoredPair.limb, limb);
    EXPECT_EQ(restoredPair.carry, carry);
}

} // namespace

static_assert(noexcept(bigint::shiftLimbLeft(0, 0, 0)));
static_assert(noexcept(bigint::shiftLimbRight(0, 0, 0)));
static_assert(bigint::shiftLimbLeft(STORAGE_MAX, 0, 0).limb == STORAGE_MAX);
static_assert(bigint::shiftLimbRight(STORAGE_MAX, 0, 0).limb == STORAGE_MAX);
static_assert(bigint::shiftLimbLeft(STORAGE_MAX, 1, 1).limb == STORAGE_MAX);
static_assert(bigint::shiftLimbLeft(STORAGE_MAX, 1, 1).carry == 1);
static_assert(bigint::shiftLimbRight(STORAGE_MAX, 1, 1).limb == STORAGE_MAX);
static_assert(bigint::shiftLimbRight(STORAGE_MAX, 1, 1).carry == 1);

TEST(BigintLimbArithmetic, ShiftBoundaryValues) {
    for (unsigned int bits = 0; bits <= bigint::SHIFT_CHUNK_BITS; ++bits) {
        const limb_t factor = limb_t{1} << bits;
        const limb_t divisor = STORAGE_MASK / factor;
        const limb_t limbs[]{0, 1, divisor - 1, divisor < STORAGE_MASK ? divisor : STORAGE_MAX,
                            STORAGE_MAX - 1, STORAGE_MAX};
        const limb_t carries[]{0, factor / 2, factor - 1};
        for (const limb_t limb : limbs) {
            for (const limb_t carry : carries) {
                expectShiftPrimitives(limb, bits, carry);
            }
        }
    }
}

TEST(BigintLimbArithmetic, DeterministicShiftOracle) {
    std::mt19937_64 generator(48144);
    for (unsigned int bits = 0; bits <= bigint::SHIFT_CHUNK_BITS; ++bits) {
        const limb_t factor = limb_t{1} << bits;
        for (int i = 0; i < 64; ++i) {
            const limb_t limb = generator() % STORAGE_MASK;
            const limb_t carry = generator() % factor;
            expectShiftPrimitives(limb, bits, carry);
        }
    }
}
