/// @file
/// @brief Native-width arithmetic primitives for BigInt magnitude limbs.

#ifndef CSC_481_BIGINT_LIMB_ARITHMETIC_HPP
#define CSC_481_BIGINT_LIMB_ARITHMETIC_HPP

#include "bigint_config.hpp"
#include <limits>
#include <bit>

namespace bigint {
	/// @brief Exact unsigned product represented as two base-STORAGE_MASK limbs.
	struct LimbProduct {
		limb_t low; ///< Least significant magnitude limb.
		limb_t high; ///< Most significant magnitude limb.
	};

	/// @brief Multiplies two magnitude limbs without a wider native integer type.
	/// @param lhs Left magnitude limb.
	/// @param rhs Right magnitude limb.
	/// @pre Both operands are in [0, STORAGE_MAX].
	/// @return Two magnitude limbs, satisfying product = high * STORAGE_MASK + low mathematically.
	/// @note Both result limbs are in [0, STORAGE_MAX]. No allocation or input validation is performed.
	/// @details Splits each limb into two half-radix digits. For the current base 10^18 the half-radix
	/// is 10^9; the bottom product is below STORAGE_MASK and the middle sum is below twice STORAGE_MASK.
	[[nodiscard]] constexpr LimbProduct multiplyLimbs(const limb_t lhs, const limb_t rhs) noexcept {
		static_assert(LIMB_DIGITS % 2 == 0,
		              "Multiplication requires an even number of decimal digits per limb");
		constexpr limb_t halfBase = powersOf10[LIMB_DIGITS / 2];
		static_assert(halfBase * halfBase == STORAGE_MASK);
		static_assert(STORAGE_MAX <= std::numeric_limits<limb_t>::max() / 2,
		              "Half-limb products must fit in limb_t");

		const limb_t aLow = lhs % halfBase;
		const limb_t aHigh = lhs / halfBase;
		const limb_t bLow = rhs % halfBase;
		const limb_t bHigh = rhs / halfBase;
		const limb_t bottom = aLow * bLow;
		const limb_t middle = aLow * bHigh + aHigh * bLow + bottom / halfBase;
		return {
			( middle % halfBase ) * halfBase + bottom % halfBase,
			aHigh * bHigh + middle / halfBase
		};
	}

	/// @brief Maximum bit count supported by a single limb-shifting operation.
	/// @details Derived from the largest power of two dividing STORAGE_MASK: 18 bits for base 10^18.
	/// This is a radix-divisibility bound, not the 60-bit width of STORAGE_MAX.
	/// @note Does not limit the complete BigInt shift count.
	inline constexpr unsigned int SHIFT_CHUNK_BITS =
		static_cast<unsigned int>(std::countr_zero(STORAGE_MASK));

	static_assert(STORAGE_MASK > 1);
	static_assert(SHIFT_CHUNK_BITS > 0);
	static_assert(SHIFT_CHUNK_BITS < std::numeric_limits<limb_t>::digits);

	/// @brief Result of a single magnitude-limb shift.
	struct LimbShiftResult {
		/// @brief Resulting magnitude limb.
		limb_t limb;
		/// @brief Outgoing carry or remainder.
		limb_t carry;
	};


	/// @brief Shifts a magnitude limb left with an incoming carry.
	/// @param limb Input magnitude limb.
	/// @param bits Number of bits to shift.
	/// @param carry Incoming carry from the less significant limb.
	/// @pre limb is in [0, STORAGE_MAX].
	/// @pre bits is in [0, SHIFT_CHUNK_BITS].
	/// @pre carry is less than 2 raised to bits.
	/// @return Shifted limb and outgoing carry, each less than STORAGE_MASK and 2 raised to bits, respectively.
	/// @note Since 2 raised to bits divides STORAGE_MASK, splitting at STORAGE_MASK / factor
	/// keeps the computed limb within the radix even when the full product would overflow limb_t.
	/// No allocation, input validation, or wider integer type is required.
	[[nodiscard]] constexpr LimbShiftResult shiftLimbLeft(const limb_t limb, const unsigned int bits, const limb_t carry) noexcept {
		const limb_t factor = limb_t{1} << bits;
		const limb_t divisor = STORAGE_MASK / factor;

		return {
			( limb % divisor ) * factor + carry,
			limb / divisor
		};
	}

	/// @brief Shifts a magnitude limb right with an incoming remainder.
	/// @param limb Input magnitude limb.
	/// @param bits Number of bits to shift.
	/// @param carry Incoming remainder from the more significant limb.
	/// @pre limb is in [0, STORAGE_MAX].
	/// @pre bits is in [0, SHIFT_CHUNK_BITS].
	/// @pre carry is less than 2 raised to bits.
	/// @return Shifted limb and outgoing remainder, each less than STORAGE_MASK and 2 raised to bits, respectively.
	/// @note Exact radix divisibility permits combining the incoming remainder and limb quotient
	/// without forming the potentially overflowing full intermediate value.
	/// No allocation, input validation, or wider integer type is required.
	[[nodiscard]] constexpr LimbShiftResult shiftLimbRight(const limb_t limb, const unsigned int bits, const limb_t carry) noexcept {
		const limb_t factor = limb_t{1} << bits;
		const limb_t multiplier = STORAGE_MASK / factor;

		return {
			carry * multiplier + limb / factor,
			limb % factor
		};
	}
}

#endif // CSC_481_BIGINT_LIMB_ARITHMETIC_HPP
