//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Number theory mathematics implementation.

#include "bigint/bigint_math.hpp"
#include "bigint_math_detail.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace bigint {

	[[nodiscard]] BigInt gcd(BigInt a, BigInt b) {
		while (!b.isZero()) {
			BigInt rem = a % b;
			a = std::move(b);
			b = std::move(rem);
		}

		if (a.isNegative()) {
			a.negate();
		}

		return a;
	}

	[[nodiscard]] BigInt lcm(const BigInt& a, const BigInt& b) {
		if (a.isZero() || b.isZero()) {
			return 0;
		}

		return bigint::abs(
			( a / bigint::gcd(a, b) ) * b
		);
	}

	[[nodiscard]] ExtendedGcdResult extendedGcd(BigInt a, BigInt b) {
		if (a.isZero() && b.isZero()) {
			return {0, 0, 0};
		}

		const bool negativeA = a.isNegative();
		const bool negativeB = b.isNegative();

		if (negativeA) {
			a.negate();
		}
		if (negativeB) {
			b.negate();
		}

		BigInt x0 = 1, x1 = 0;
		BigInt y0 = 0, y1 = 1;

		while (!b.isZero()) {
			auto [quotient, remainder] = a.divmod(b);

			// The current b already contains the GCD.
			// Avoid calculating coefficients for a zero remainder.
			if (remainder.isZero()) {
				a.swap(b);
				x0.swap(x1);
				y0.swap(y1);
				break;
			}

			a.swap(b);
			b.swap(remainder);

			x0 -= quotient * x1;
			x0.swap(x1);

			y0 -= quotient * y1;
			y0.swap(y1);
		}

		if (negativeA) {
			x0.negate();
		}
		if (negativeB) {
			y0.negate();
		}

		return {
			std::move(a),
			std::move(x0),
			std::move(y0)
		};
	}

	[[nodiscard]] bool isCoprime(const BigInt& a, const BigInt& b) {
		return bigint::gcd(a, b) == 1;
	}

	[[nodiscard]] int jacobi(const BigInt& num, BigInt modulus) {
		if (!modulus.isPositive() || modulus.isEven()) {
			throw std::domain_error{
				"Jacobi symbol requires a positive odd modulus"
			};
		}

		BigInt numerator = bigint::mod(num, modulus);

		int sign = 1;

		constexpr auto chunkBits =
			detail::mathBinaryChunkBits;

		static_assert(chunkBits >= 3);

		while (!numerator.isZero()) {
			const limb_t residue8 =
				modulus.getFirstLimb() % 8;

			const bool flipForTwo =
				residue8 == 3 || residue8 == 5;

			// Remove factors of two in safe binary chunks.
			while (numerator.isEven()) {
				const auto bits = std::min(
					std::countr_zero(numerator.getFirstLimb()),
					chunkBits
				);

				numerator >>= bits;

				if (flipForTwo && bits % 2 != 0) {
					sign = -sign;
				}
			}

			// Apply quadratic reciprocity.
			if (numerator.getFirstLimb() % 4 == 3 &&
				modulus.getFirstLimb() % 4 == 3) {
				sign = -sign;
			}

			numerator.swap(modulus);
			numerator %= modulus;
		}

		return modulus == 1 ? sign : 0;
	}

} // namespace bigint
