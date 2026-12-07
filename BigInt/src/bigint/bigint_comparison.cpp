//
// Created by artyk on 12/2/26.
//

/// @file
/// @brief BigInt comparisons against BigInt objects and decimal text.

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

	const std::strong_ordering result = this->compareMagnitude(b);

	if (this->isNegative()) {
		return 0 <=> result;
	}
	return result;
}


std::strong_ordering BigInt::compareMagnitude(const BigInt& rhs) const noexcept {
	if (this == &rhs) {
		return std::strong_ordering::equal;
	}

	const auto countOrder = this->getLimbCount() <=> rhs.getLimbCount();
	if (countOrder != 0) {
		return countOrder;
	}

	auto left = this->m_lstDigits.crbegin();
	auto right = rhs.m_lstDigits.crbegin();
	const auto end = this->m_lstDigits.crend();

	for (; left != end; ++left, ++right) {
		const auto limbOrder = *left <=> *right;
		if (limbOrder != 0) {
			return limbOrder;
		}
	}

	return std::strong_ordering::equal;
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

	return this->compareDecimalString(
		validation.intPart,
		validation.negative,
		!validation.decPart.empty()
	);
}

bool BigInt::operator==(const std::string_view str) const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}

	const auto validation = bigint::strIsNum(str);

	if (validation.status != bigint::StrValidation::ValStatus::Valid
		|| !validation.decPart.empty()) {
		return false;
	}

	return this->compareDecimalString(
		validation.intPart,
		validation.negative,
		false
	) == 0;
}

std::strong_ordering BigInt::compareDecimalString(std::string_view intPart, const bool negative,
                                                  const bool hasFraction) const noexcept {
	// Compare signs.
	if (this->isNegative() != negative) {
		return negative
			       ? std::strong_ordering::greater
			       : std::strong_ordering::less;
	}

	// Compare magnitude lengths.
	const std::size_t limbCount =
		1 + ( intPart.size() - 1 ) / LIMB_DIGITS;

	std::strong_ordering result = this->getLimbCount() <=> limbCount;

	if (result != 0) {
		goto finish;
	}

	// Compare integer magnitudes.
	{
		std::size_t groupSize =
			1 + ( intPart.size() - 1 ) % LIMB_DIGITS;

		const auto end = this->m_lstDigits.crend();

		for (auto it = this->m_lstDigits.crbegin(); it != end; ++it) {
			result = *it <=> parseDecimalLimb(intPart.substr(0, groupSize));

			if (result != 0) {
				goto finish;
			}

			intPart.remove_prefix(groupSize);
			groupSize = LIMB_DIGITS;
		}
	}

	// Integer magnitudes are equal.
	if (hasFraction) {
		result = std::strong_ordering::less;
	}

finish:
	return negative ? 0 <=> result : result;
}
