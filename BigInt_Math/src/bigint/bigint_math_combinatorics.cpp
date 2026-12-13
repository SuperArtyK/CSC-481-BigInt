//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Combinatorics mathematics implementation.

#include "bigint/bigint_math.hpp"
#include "bigint_math_detail.hpp"
#include <cstddef>
#include <stdexcept>

namespace bigint::detail {

	// Preconditions: n is normalised and nonnegative.
	// n! >= 10^S, where S = sum(n - 10^j + 1) over 10^j <= n.
	// Reject only when this lower bound proves that n! cannot fit.
	[[nodiscard]] bool factorialExceedsCapacity(const BigInt& n, const std::size_t maxLimbs) {
		if (maxLimbs == 0) {
			return true;
		}
		if (n < 10) {
			return false;
		}

		BigInt remainingDigits = maxLimbs;
		remainingDigits *= LIMB_DIGITS;

		// Do not construct a power of ten larger than n.
		const BigInt lastPower = n / 10;
		for (BigInt power = 10; power <= n;) {
			const BigInt contribution = n - power + 1;
			if (contribution >= remainingDigits) {
				return true;
			}
			remainingDigits -= contribution;

			if (power > lastPower) {
				break;
			}
			power *= 10;
		}

		return false;
	}

} // namespace bigint::detail

namespace bigint {

	[[nodiscard]] BigInt factorial(const BigInt& val) {
		if (val.isNegative()) {
			throw std::domain_error{
				"Factorial of negative values is undefined"
			};
		}
		BigInt result = 1;
		if (detail::factorialExceedsCapacity(val, result.getMaxLimbCount())) {
			throw std::length_error{
				"Factorial exceeds maximum limb storage capacity"
			};
		}

		if (const auto native = val.toInt<std::size_t>()) {
			for (std::size_t i = *native; i > 1; --i) {
				result *= i;
			}
		}
		else {
			// No arbitrary native-width restriction on the argument.
			for (BigInt i = val; i > 1; --i) {
				result *= i;
			}
		}
		return result;
	}

	[[nodiscard]] BigInt gamma(const BigInt& val) {
		if (!val.isPositive()) {
			throw std::domain_error{
				"Gamma of 0 or negative values is undefined"
			};
		}
		return factorial(val - 1);
	}

	[[nodiscard]] BigInt tgamma(const BigInt& num) {
		return bigint::gamma(num);
	}

	[[nodiscard]] BigInt binomial(const BigInt& n, BigInt k) {
		if (n.isNegative() || k.isNegative()) {
			throw std::domain_error{
				"Binomial coefficients require nonnegative arguments"
			};
		}

		if (k > n) {
			return 0;
		}

		BigInt numerator = n - k;

		// Apply symmetry while preserving numerator = n - k.
		if (k > numerator) {
			k.swap(numerator);
		}

		if (k.isZero()) {
			return 1;
		}

		// First recurrence term has denominator 1.
		++numerator;
		BigInt result = numerator;

		for (BigInt i = 2; i <= k; ++i) {
			++numerator;

			const BigInt common = bigint::gcd(numerator, i);

			if (common == 1) {
				result /= i;
				result *= numerator;
			}
			else {
				const BigInt denominator = i / common;

				if (denominator != 1) {
					result /= denominator;
				}

				result *= numerator / common;
			}
		}

		return result;
	}

} // namespace bigint
