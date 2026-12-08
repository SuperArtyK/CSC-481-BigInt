//
// Created by artyk on 12/6/26.
//

/// @file
/// @brief Inline implementations of BigInt arithmetic operators.

#ifndef CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP
#define CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP

#include "bigint_declaration.hpp"
#include <bit>
#include <stdexcept>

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

// riiight. The bigint can easily overflow
// if the operand is too big. Uh...throw in this case?
// Not the exact guarantee, but more than enough to deter sillyness
// otherwise computer explodes
inline void BigInt::validateLeftShiftCapacity(const BigInt& count) const {
	if (isZero() || count.isZero()) {
		return;
	}

	// Let B be STORAGE_MASK, L the current limb count, M the maximum limb count,
	// w = bit_width(B - 1), and h = floor(log2(the leading limb)).
	// The magnitude is at least 2^h * B^(L - 1), and B <= 2^w.
	// A count n >= (M - L + 1) * w - h therefore gives a magnitude >= B^M.
	// This proves rejection at the bound, but smaller counts can also exceed capacity.
	// Use BigInt for the threshold so the native size arithmetic cannot overflow.
	constexpr auto limbBitWidth = std::bit_width(STORAGE_MAX);

	const auto leadingBits = std::bit_width(getLastLimb()) - 1;

	const auto availableLimbs = m_lstDigits.max_size() - getLimbCount();

	BigInt threshold = availableLimbs + 1;

	threshold *= limbBitWidth;
	threshold -= leadingBits;

	if (count >= threshold) {
		throw std::length_error(
			"Left shift exceeds maximum limb storage capacity"
		);
	}
}


#endif //CSC_481_BIGINT_BIGINT_ARITHMETIC_HPP
