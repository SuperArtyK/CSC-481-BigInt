//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Arithmetic mathematics implementation.

#include "bigint/bigint_math.hpp"

namespace bigint {

	[[nodiscard]] BigInt midpoint(const BigInt& a, const BigInt& b) {
		const bool negativeA = a.isNegative();

		if (negativeA == b.isNegative()) {
			return a + (b - a) / 2;
		}

		const BigInt sum = a + b;
		BigInt result = sum / 2;

		// Correct truncation if it rounded away from a.
		if (sum.isOdd() &&
			sum.isNegative() == negativeA) {
			if (negativeA) {
				--result;
			}
			else {
				++result;
			}
		}

		return result;
	}

	[[nodiscard]] BigInt lerp(const BigInt& a, const BigInt& b, const BigInt& t) {
		if (t.isZero() || a == b) {
			return a;
		}

		if (t == 1) {
			return b;
		}

		// Extrapolate from the nearer endpoint.
		if (t > 1) {
			return b + (b - a) * (t - 1);
		}

		return a + (b - a) * t;
	}

} // namespace bigint
