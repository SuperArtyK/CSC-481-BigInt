//
// Created by artyk on 12/6/26.
//

/// @file
/// @brief Inline implementations of BigInt arithmetic operators.

#ifndef CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP
#define CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP

#include "bigint_declaration.hpp"


inline BigInt& BigInt::operator++() {
	return *this += 1;
}

inline BigInt BigInt::operator++(int) {
	BigInt prev = *this;
	++( *this );
	return prev;
}

inline BigInt& BigInt::operator--() {
	return *this -= 1;
}

inline BigInt BigInt::operator--(int) {
	BigInt prev = *this;
	--( *this );
	return prev;
}

//I dont wanna copypaste codeeee
// Fine this will do for now
inline void BigInt::validateShiftCount(const BigInt& count) {
	if (count.isNegative()) {
		throw std::domain_error("Shift count cannot be negative");
	}
}

#endif //CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP
