//
// Created by artyk on 12/10/26.
//

#ifndef CSC_481_BIGINT_BIGINT_MATH_HPP
#define CSC_481_BIGINT_BIGINT_MATH_HPP

#include  "bigint/bigint.hpp"

namespace bigint {
	
	inline BigInt pow(const BigInt& val, const BigInt& exponent) {
		
		if (!val) {
			if (exponent.isNegative()) {
				throw std::domain_error{
					"Zero to the power of negative values is undefined"
				};
			}
			if (!exponent) {
				return 1;
			}
			return 0;
		}
		if (val == 1) {
			return 1;
		}
		if (val == -1) {
			if (exponent.isOdd()) {
				return -1;
			}
			return 1;
		}
		
		if (exponent.isNegative()) {
			return 0;
		}
		if (!exponent) {
			return val;
		}
		
		if (val == 2) {
			return BigInt(1) << exponent;
		}
		
		
		BigInt x = val, y = 1;
		BigInt exp = exponent;
		
		while (exp > 1) {
			if (exp.isOdd()) {
				y *= x;
				exp--;
			}
			x *= x;
			exp /= 2;
		}
		
		
		return x*y;
	}
	
	
	inline BigInt abs(const BigInt& val) {
		if (val.isNegative()) {
			return -val;
		}
		return val;
	}
	
	
	inline BigInt factorial(const BigInt& val) {
		if (val.isNegative()) {
			throw std::domain_error{
				"Factorial of negative values is undefined"
			};
		}
		const auto facI = val.toInt<std::size_t>();
		
		if (!facI) {
			throw std::domain_error{
				"Factorial value is too large, will overflow!"
			};
		}
		
		BigInt result = 1;
		for (std::size_t i = facI.value(); i > 1; i--) {
			result *= i;
		}
		return result;
	}
	
	inline BigInt gamma(const BigInt& val) {
		if (val < 0) {
			throw std::domain_error{
				"Gamma of 0 or negative values is undefined"
			};
		}
		factorial(val+1);
	}
	
	
}


#endif //CSC_481_BIGINT_BIGINT_MATH_HPP
