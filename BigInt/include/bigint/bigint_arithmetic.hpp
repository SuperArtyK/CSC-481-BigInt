//
// Created by artyk on 12/6/26.
//

#ifndef CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP
#define CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP

#include "bigint_declaration.hpp"


inline BigInt& BigInt::operator++() {
	return *this += 1;
}

inline BigInt BigInt::operator++(int) {
	BigInt prev = *this;
	this->operator+=(1);
	return prev;
}

inline BigInt& BigInt::operator--() {
	return *this -= 1;
}

inline BigInt BigInt::operator--(int) {
	BigInt prev = *this;
	this->operator-=(1);
	return prev;
}

#endif //CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP
