//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Inline elementary mathematics definitions.

#ifndef CSC_481_BIGINT_BIGINT_MATH_ELEMENTARY_HPP
#define CSC_481_BIGINT_BIGINT_MATH_ELEMENTARY_HPP

#include "bigint_math_declaration.hpp"
#include <stdexcept>

namespace bigint {

	[[nodiscard]] inline BigInt sqrt(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Square root of negative values is undefined"
			};
		}

		return bigint::root(num, 2);
	}

	[[nodiscard]] inline BigInt cbrt(const BigInt& num) {
		return bigint::root(num, 3);
	}

	[[nodiscard]] inline BigInt log10(const BigInt& num) {
		if (num.isNegative() || num.isZero()) {
			throw std::domain_error(
				"Logarithm requires a positive argument"
			);
		}

		return num.getDigitCountExact() - 1;
	}

	[[nodiscard]] inline BigInt log2(const BigInt& num) {
		return bigint::log(num, 2);
	}

	[[nodiscard]] inline BigInt exp2(const BigInt& num) {
		if (num.isNegative()) {
			return 0;
		}

		return BigInt(1) << num;
	}

} // namespace bigint

#endif // CSC_481_BIGINT_BIGINT_MATH_ELEMENTARY_HPP
