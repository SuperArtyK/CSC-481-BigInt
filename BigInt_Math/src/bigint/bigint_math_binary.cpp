//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Binary mathematics implementation.

#include "bigint/bigint_math.hpp"
#include "bigint_math_detail.hpp"
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace bigint {

	[[nodiscard]] bool isPowerOfTwo(const BigInt& num) {
		if (!num.isPositive()) {
			return false;
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::has_single_bit(*native);
		}

		constexpr auto chunkBits = detail::mathBinaryChunkBits;
		constexpr limb_t chunkBase = limb_t{1} << chunkBits;

		BigInt remaining = num;

		while (true) {
			if (remaining.getFirstLimb() % chunkBase != 0) {
				return false;
			}

			remaining >>= chunkBits;

			if (const auto native = remaining.toInt<std::uintmax_t>()) {
				return std::has_single_bit(*native);
			}
		}
	}

	[[nodiscard]] BigInt bitWidth(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Binary width requires a nonnegative argument"
			};
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::bit_width(*native);
		}

		constexpr auto radixBits =
			std::bit_width(STORAGE_MASK) - 1;

		static_assert(radixBits > 0);

		BigInt remaining = num;
		BigInt width = 0;

		while (true) {
			// Derive a lower bound on the binary exponent.
			BigInt shift = remaining.getLimbCount() - 1;

			shift *= radixBits;
			shift += std::bit_width(
				remaining.getLastLimb()
			) - 1;

			remaining >>= shift;
			width += shift;

			if (const auto native =
					remaining.toInt<std::uintmax_t>()) {
				width += std::bit_width(*native);
				return width;
			}
		}
	}

	[[nodiscard]] BigInt bitFloor(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Binary floor requires a nonnegative argument"
			};
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::bit_floor(*native);
		}

		return BigInt(1) << (bigint::bitWidth(num) - 1);
	}

	[[nodiscard]] BigInt bitCeil(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Binary ceiling requires a nonnegative argument"
			};
		}

		if (num.isZero()) {
			return 1;
		}

		BigInt result = bigint::bitFloor(num);

		if (result != num) {
			result <<= 1;
		}

		return result;
	}

	[[nodiscard]] BigInt popcount(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Population count requires a nonnegative argument"
			};
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::popcount(*native);
		}

		constexpr auto chunkBits =
			detail::mathBinaryChunkBits;

		constexpr limb_t chunkMask =
			detail::mathBinaryChunkMask;

		static_assert(chunkBits > 0);

		BigInt remaining = num;
		BigInt count = 0;

		while (true) {
			const limb_t bits =
				remaining.getFirstLimb() & chunkMask;

			count += std::popcount(bits);

			remaining >>= chunkBits;

			if (const auto native =
					remaining.toInt<std::uintmax_t>()) {
				count += std::popcount(*native);
				return count;
			}
		}
	}

	[[nodiscard]] BigInt countrZero(const BigInt& num) {
		if (!num.isPositive()) {
			throw std::domain_error{
				"Trailing zero count requires a positive argument"
			};
		}

		if (num.isOdd()) {
			return 0;
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::countr_zero(*native);
		}

		return detail::powerMultiplicity<2>(num);
	}

	[[nodiscard]] BigInt countrOne(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Trailing one count requires a nonnegative argument"
			};
		}

		if (num.isEven()) {
			return 0;
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::countr_one(*native);
		}

		constexpr auto chunkBits =
			detail::mathBinaryChunkBits;

		constexpr limb_t chunkMask =
			detail::mathBinaryChunkMask;

		static_assert(chunkBits > 0);

		BigInt remaining = num;
		BigInt count = 0;

		while (true) {
			const limb_t bits =
				remaining.getFirstLimb() & chunkMask;

			const auto ones = std::countr_one(bits);

			count += ones;

			if (ones < chunkBits) {
				return count;
			}

			remaining >>= chunkBits;

			if (const auto native =
					remaining.toInt<std::uintmax_t>()) {
				count += std::countr_one(*native);
				return count;
			}
		}
	}

} // namespace bigint
