//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Inline arithmetic mathematics definitions.

#ifndef CSC_481_BIGINT_BIGINT_MATH_ARITHMETIC_HPP
#define CSC_481_BIGINT_BIGINT_MATH_ARITHMETIC_HPP

#include "bigint_math_declaration.hpp"

namespace bigint {

	[[nodiscard]] inline BigInt abs(const BigInt& val) {
		if (val.isNegative()) {
			return -val;
		}
		return val;
	}

	[[nodiscard]] inline BigInt fdim(const BigInt& a, const BigInt& b) {
		if (a <= b) {
			return 0;
		}

		return a - b;
	}

	[[nodiscard]] inline BigInt fma(const BigInt& a, const BigInt& b, const BigInt& c) {
		return a * b + c;
	}

	[[nodiscard]] inline BigInt copysign(BigInt a, const BigInt& b) {
		if (a.isNegative() != b.isNegative()) {
			a.negate();
		}

		return a;
	}

} // namespace bigint

#endif // CSC_481_BIGINT_BIGINT_MATH_ARITHMETIC_HPP
