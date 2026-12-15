//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Modular mathematics implementation.

#include "bigint/bigint_math.hpp"
#include "bigint_math_detail.hpp"
#include <algorithm>
#include <bit>
#include <stdexcept>
#include <vector>

namespace bigint::detail {

	// Preconditions:
	// modulus > 0
	// 0 <= a < modulus
	// 0 <= b < modulus
	/// @brief Calculates the modular sum of two already reduced residues.
	/// @param a First canonical residue.
	/// @param b Second canonical residue.
	/// @param modulus Positive modulus.
	/// @pre All operands are normalised, modulus > 0, and both residues lie in [0, modulus).
	/// @return The canonical residue of the sum modulo modulus.
	[[nodiscard]] static BigInt addmodReduced(const BigInt& a, const BigInt& b, const BigInt& modulus) {
		const BigInt gap = modulus - b;

		if (a >= gap) {
			return a - gap;
		}

		return a + b;
	}

	// Preconditions:
	// modulus > 0
	// 0 <= a < modulus
	// 0 <= b < modulus
	/// @brief Calculates the modular product of two already reduced residues.
	/// @param a First canonical residue.
	/// @param b Second canonical residue.
	/// @param modulus Positive modulus.
	/// @pre All operands are normalised, modulus > 0, and both residues lie in [0, modulus).
	/// @return The canonical residue of the product modulo modulus.
	[[nodiscard]] static BigInt mulmodReduced(const BigInt& a, const BigInt& b, const BigInt& modulus) {
		if (a.isZero() || b.isZero()) {
			return 0;
		}

		if (a == 1) {
			return b;
		}
		if (b == 1) {
			return a;
		}

		const auto maxProductLimbs = std::min(
			a.getMaxLimbCount(),
			std::vector<limb_t>{}.max_size()
		);

		const auto aLimbs = a.getLimbCount();
		const auto bLimbs = b.getLimbCount();

		// Prefer ordinary multiplication when its workspace fits.
		if (aLimbs <= maxProductLimbs &&
			bLimbs <= maxProductLimbs - aLimbs) {
			return ( a * b ) % modulus;
		}

		// Mutable copies are needed only for the fallback.
		BigInt left = a;
		BigInt right = b;

		if (left < right) {
			left.swap(right);
		}

		BigInt result = 0;

		while (!right.isZero()) {
			if (right.isOdd()) {
				result = detail::addmodReduced(
					result, left, modulus
				);
			}

			right >>= 1;

			if (!right.isZero()) {
				left = detail::addmodReduced(
					left, left, modulus
				);
			}
		}

		return result;
	}

} // namespace bigint::detail

namespace bigint {

	[[nodiscard]] BigInt mod(const BigInt& num, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		BigInt result = num % modulus;

		if (result.isNegative()) {
			result += modulus;
		}

		return result;
	}

	[[nodiscard]] BigInt addmod(const BigInt& a, const BigInt& b, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		return detail::addmodReduced(
			bigint::mod(a, modulus),
			bigint::mod(b, modulus),
			modulus
		);
	}

	[[nodiscard]] BigInt mulmod(const BigInt& a, const BigInt& b, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		return detail::mulmodReduced(
			bigint::mod(a, modulus),
			bigint::mod(b, modulus),
			modulus
		);
	}

	[[nodiscard]] BigInt modInverse(const BigInt& num, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		const auto result = bigint::extendedGcd(
			bigint::mod(num, modulus),
			modulus
		);

		if (result.gcd != 1) {
			throw std::domain_error{
				"Modular inverse does not exist"
			};
		}

		return bigint::mod(result.x, modulus);
	}

	[[nodiscard]] BigInt powmod(const BigInt& base, BigInt exponent, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		if (exponent.isZero()) {
			return 1;
		}

		BigInt current;

		if (exponent.isNegative()) {
			current = bigint::modInverse(base, modulus);
			exponent.negate();
		}
		else {
			current = bigint::mod(base, modulus);
		}

		if (current.isZero() || current == 1) {
			return current;
		}

		constexpr auto chunkBits =
			detail::mathBinaryChunkBits;

		constexpr limb_t chunkMask =
			detail::mathBinaryChunkMask;

		static_assert(chunkBits > 0);

		BigInt result = 1;

		while (!exponent.isZero()) {
			limb_t bits =
				exponent.getFirstLimb() & chunkMask;

			exponent >>= chunkBits;

			const auto bitsToProcess = exponent.isZero()
				                           ? std::bit_width(bits)
				                           : chunkBits;

			for (int i = 0; i < bitsToProcess; ++i) {
				if (bits & limb_t{1}) {
					result = detail::mulmodReduced(
						result, current, modulus
					);
				}

				bits >>= 1;

				// Do not square after the final exponent bit.
				if (i + 1 < bitsToProcess ||
					!exponent.isZero()) {
					current = detail::mulmodReduced(
						current, current, modulus
					);
				}
			}
		}

		return result;
	}

} // namespace bigint
