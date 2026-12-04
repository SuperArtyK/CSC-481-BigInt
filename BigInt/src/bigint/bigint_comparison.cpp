//
// Created by artyk on 12/2/26.
//

#include "bigint/bigint.hpp"
#include <stdexcept>

bool BigInt::operator==(const BigInt& b) const {
	// optimisation for self-comparisons.
	// Why? Uh..because developers
	if (this == &b) {
		return true;
	}
	return ( this->m_bNegative == b.m_bNegative && this->m_lstDigits == b.m_lstDigits );
}

// Damn, Jimmy, are those spaceship operators?
// Good eye, Tychus, we can use them to shorten the code we need to write
std::strong_ordering BigInt::operator<=>(const BigInt& b) const {
	if (this == &b) {
		return std::strong_ordering::equal;
	}

	// Non-normalised numbers? Oh hell Jimmy, I don't care for that notion one bit
	if (!this->isNormalised() || !b.isNormalised()) {
		cdbg << "Either of bigint's isn't normalised, ouch!" << NLC;
		throw std::logic_error("Both BigInt's must be normalised");
	}

	//negativity first
	if (this->isNegative() != b.isNegative()) {
		return ( this->isNegative() ) ? std::strong_ordering::less : std::strong_ordering::greater;
	}

	//now digit length
	std::strong_ordering result = this->getLimbCount() <=> b.getLimbCount();

	if (result == std::strong_ordering::equal) {
		auto lhs = this->m_lstDigits.crbegin();
		auto rhs = b.m_lstDigits.crbegin();
		const auto end = this->m_lstDigits.crend();

		for (; lhs != end; ++lhs, ++rhs) {
			result = *lhs <=> *rhs;

			if (result != std::strong_ordering::equal) {
				break;
			}
		}
	}

	if (this->isNegative()) {
		return 0 <=> result;
	}
	return result;
}


// I'll uh, just copy most of the code from constructions
// :3
std::partial_ordering BigInt::operator<=>(const std::string_view str) const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}

	const auto validation = bigint::strIsNum(str);

	if (validation.status != bigint::StrValidation::ValStatus::Valid) {
		return std::partial_ordering::unordered;
	}

	// Compare signs.
	const bool negative = this->isNegative();

	if (negative != validation.negative) {
		return negative ? std::partial_ordering::less : std::partial_ordering::greater;
	}

	// Compare magnitude lengths.
	std::string_view digits = validation.intPart;

	const std::size_t limbCount = 1 + ( digits.size() - 1 ) / LIMB_DIGITS;

	std::strong_ordering result = this->getLimbCount() <=> limbCount;

	if (result != 0) {
		// moar goto's yeyyyyy
		goto finish;
	}

	// Compare integer magnitudes.
	{
		std::size_t groupSize = 1 + ( digits.size() - 1 ) % LIMB_DIGITS;

		const auto end = this->m_lstDigits.crend();

		for (auto it = this->m_lstDigits.crbegin(); it != end; ++it) {
			result = *it <=> parseDecimalLimb(digits.substr(0, groupSize));

			if (result != 0) {
				// these gotos give us whole 7% of performance boost. 
				// though it makes the algo simpler to look at
				goto finish;
			}

			digits.remove_prefix(groupSize);
			groupSize = LIMB_DIGITS;
		}
	}

	// Integer magnitudes are equal.
	if (!validation.decPart.empty()) {
		result = std::strong_ordering::less;
	}

finish:
	return negative ? 0 <=> result : result;
}

/// @TODO Create a shared implementation for string comparison and add early exits for equality
bool BigInt::operator==(std::string_view str) const {
	return this->operator<=>(str) == 0;
}
