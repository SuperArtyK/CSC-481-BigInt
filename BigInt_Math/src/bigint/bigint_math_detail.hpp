//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Private helpers shared between Math implementation files.

#ifndef CSC_481_BIGINT_BIGINT_MATH_DETAIL_HPP
#define CSC_481_BIGINT_BIGINT_MATH_DETAIL_HPP

#include "bigint/bigint_math_declaration.hpp"
#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>

namespace bigint::detail {

	// The radix is divisible by 2^mathBinaryChunkBits. This is independent
	// of the maximum chunk size supported by Core's shift implementation.
	/// @brief Number of low binary bits determined solely by the lowest decimal limb.
	/// @note Equal to the multiplicity of two in the storage radix.
	inline constexpr auto mathBinaryChunkBits = std::countr_zero(STORAGE_MASK);
	static_assert(mathBinaryChunkBits > 0);
	static_assert(mathBinaryChunkBits < std::numeric_limits<limb_t>::digits);
	/// @brief Bit mask selecting the guaranteed low binary chunk.
	inline constexpr limb_t mathBinaryChunkMask = (limb_t{1} << mathBinaryChunkBits) - 1;

	// Preconditions: n is normalised and nonnegative.
	/// @brief Tests a conservative lower bound on the storage needed for n!.
	/// @param n Nonnegative factorial argument.
	/// @param maxLimbs Maximum number of magnitude limbs.
	/// @pre n is normalised and nonnegative.
	/// @return True if the result is provably too large; false if the bound is inconclusive.
	/// @note For a positive capacity the bound sums n - 10^j + 1 over powers 10^j <= n with j >= 1.
	[[nodiscard]] bool factorialExceedsCapacity(const BigInt& n, const std::size_t maxLimbs);

	// Preconditions:
	// magnitude is normalised and nonzero.
	/// @brief Counts the multiplicity of a radix prime factor in a nonzero magnitude.
	/// @tparam Prime Supported prime divisor of the radix, either 2 or 5.
	/// @param magnitude Signed nonzero integer, copied for reduction.
	/// @pre magnitude is normalised and nonzero.
	/// @return Largest nonnegative exponent e such that Prime raised to e divides magnitude.
	template <limb_t Prime>
	[[nodiscard]] inline BigInt powerMultiplicity(BigInt magnitude) {
		static_assert(Prime == 2 || Prime == 5);

		if (magnitude.isNegative()) {
			magnitude.negate();
		}

		BigInt multiplicity = 0;

		while (magnitude.getFirstLimb() % Prime == 0) {
			if constexpr (Prime == 2) {
				constexpr auto chunkBits =
					detail::mathBinaryChunkBits;

				const auto bits = std::min(
					std::countr_zero(magnitude.getFirstLimb()),
					chunkBits
				);

				magnitude >>= bits;
				multiplicity += bits;
			}
			else {
				limb_t low = magnitude.getFirstLimb();
				limb_t divisor = 1;
				std::size_t count = 0;

				while (count < LIMB_DIGITS &&
					low % Prime == 0) {
					low /= Prime;
					divisor *= Prime;
					++count;
				}

				magnitude /= divisor;
				multiplicity += count;
			}
		}

		return multiplicity;
	}

} // namespace bigint::detail

#endif // CSC_481_BIGINT_BIGINT_MATH_DETAIL_HPP
