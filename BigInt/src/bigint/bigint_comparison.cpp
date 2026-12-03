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
std::partial_ordering BigInt::operator<=>(std::string_view str) const {
	if (!this->isNormalised()) {
		cdbg << "BigInt needs to be normalised for this operation" << NLC;
		throw std::logic_error("BigInt must be normalised");
	}

	// Validate the decimal representation.
	const auto validation = bigint::strIsNum(str);

	if (validation.status != bigint::StrValidation::ValStatus::Valid) {
		return std::partial_ordering::unordered;
	}

	// Remove leading zeros from the integer portion.
	std::string_view intPart = validation.intPart;

	const auto first = intPart.find_first_not_of('0');

	if (first == std::string_view::npos) {
		intPart = {};
	}
	else {
		intPart.remove_prefix(first);
	}

	// Compare numerical signs, accounting for negative zero.
	const bool negative = this->isNegative();

	const bool strNegative = validation.negative
		&& ( !intPart.empty() || validation.hasNonZeroFraction );

	if (negative != strNegative) {
		return negative
			       ? std::partial_ordering::less
			       : std::partial_ordering::greater;
	}

	std::strong_ordering result = std::strong_ordering::equal;

	// The string has a zero integer magnitude.
	if (intPart.empty()) {
		result = this->isZero()
			         ? std::strong_ordering::equal
			         : std::strong_ordering::greater;
	}
	else {
		// Compare magnitude limb counts.
		const std::size_t strLimbCount =
			1 + ( intPart.size() - 1 ) / LIMB_DIGITS;

		result = this->getLimbCount() <=> strLimbCount;

		if (result == 0) {
			// Size of the most significant decimal group.
			std::size_t groupSize =
				1 + ( intPart.size() - 1 ) % LIMB_DIGITS;

			const auto end = this->m_lstDigits.crend();

			// Compare groups in descending significance.
			for (auto it = this->m_lstDigits.crbegin();
			     it != end; ++it) {
				limb_t value = 0;

				for (std::size_t i = 0; i < groupSize; ++i) {
					value = value * 10
						+ static_cast<limb_t>(intPart[i] - '0');
				}

				result = *it <=> value;

				if (result != 0) {
					break;
				}

				intPart.remove_prefix(groupSize);
				groupSize = LIMB_DIGITS;
			}
		}
	}

	// Account for the fractional magnitude.
	if (result == 0 && validation.hasNonZeroFraction) {
		result = std::strong_ordering::less;
	}

	// Reverse magnitude ordering for negative operands.
	return negative ? 0 <=> result : result;
}

bool BigInt::operator==(std::string_view str) const {
	return this->operator<=>(str) == 0;
}