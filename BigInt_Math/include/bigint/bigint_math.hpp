//
// Created by artyk on 12/10/26.
//

#ifndef CSC_481_BIGINT_BIGINT_MATH_HPP
#define CSC_481_BIGINT_BIGINT_MATH_HPP

#include  "bigint/bigint.hpp"

namespace bigint {
	
	inline BigInt pow(const BigInt& val, const BigInt& exponent) {
		
		if (exponent.isNegative()) {
			return 0;
		}
		if (!exponent) {
			return 1;
		}
		if (exponent == 1) {
			return val;
		}
		if (val == 0) {
			return 0;
		}
		if (val == 1) {
			return 1;
		}
		if (val == 2) {
			return val << exponent;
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
	
	
}


#endif //CSC_481_BIGINT_BIGINT_MATH_HPP
