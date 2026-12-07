//
// Created by artyk on 10/30/26.
//

/// @file
/// @brief BigInt construction and assignment from BigInt objects and decimal text.

#include "bigint/bigint.hpp"
#include <stdexcept>
#include <algorithm>

BigInt::BigInt() :
	m_bNegative(false) {
	cdbg << "Constructing empty bigint" << NLC;
	this->setToZero(false);
}

BigInt::BigInt(const BigInt& bint) :
	m_lstDigits(bint.m_lstDigits), m_bNegative(bint.m_bNegative) {
	cdbg << "Constructing from another bigint, limbs: " << bint.m_lstDigits.size() << ", is negative:" <<
		bigint::boolToString(bint.m_bNegative) << NLC;
}

BigInt::BigInt(BigInt&& bint) noexcept(
	DEBUGMODE == 0 && std::is_nothrow_move_constructible_v<std::deque<limb_t>>
) : m_lstDigits(std::move(bint.m_lstDigits)), m_bNegative(bint.m_bNegative) {
	cdbg << "Moving from another bigint, limbs: " << this->m_lstDigits.size() << ", is negative:" <<
		bigint::boolToString(this->m_bNegative) << NLC;
}

BigInt::BigInt(const std::string_view str) {
	cdbg << "Constructing from std::string_view; size: " << str.size() << NLC;
	this->copyFromString(str);
}

BigInt& BigInt::operator=(const BigInt& bint) {
	cdbg << "Assigning from another bigint, limbs: " << bint.m_lstDigits.size() << ", is negative:" <<
		bigint::boolToString(bint.m_bNegative) << NLC;
	if (this == &bint) {
		cdbg << "WARNING: Self assignment detected! Returning early..." << NLC;
		return *this;
	}
	this->m_lstDigits = bint.m_lstDigits;
	this->m_bNegative = bint.m_bNegative;
	return *this;
}

BigInt& BigInt::operator=(BigInt&& bint) noexcept(DEBUGMODE == 0) {
	cdbg << "Move-assignment from another bigint, limbs: " << bint.m_lstDigits.size() << ", is negative:" <<
		bigint::boolToString(bint.m_bNegative) << NLC;
	if (this == &bint) {
		cdbg << "WARNING: Self assignment detected! Returning early..." << NLC;
		return *this;
	}
	this->m_lstDigits = std::move(bint.m_lstDigits);
	this->m_bNegative = bint.m_bNegative;
	return *this;
}

BigInt& BigInt::operator=(const std::string_view str) {
	cdbg << "Assigning from std::string_view; size: " << str.size() << NLC;
	this->copyFromString(str);
	return *this;
}

void BigInt::copyFromString(const std::string_view str) {
	bigint::StrValidation result = bigint::strIsNum(str);

	if (result.status == bigint::StrValidation::ValStatus::Invalid) {
		cdbg << "Passed string is sadly invalid" << NLC;
		throw std::invalid_argument{"Passed string is not a number!"};
	}

	this->copyFromValidString(result);
}

void BigInt::copyFromValidString(const bigint::StrValidation& result) {
	cdbg << "Copying values from the validated string." << NLC;
	cdbg << "Integer part size: " << result.intPart.size()
		<< "; Fraction part size: " << result.decPart.size()
		<< "; Negative: " << bigint::boolToString(result.negative)
		<< NLC;

	// Empty input or zero integer magnitude.
	if (result.status == bigint::StrValidation::ValStatus::Empty || result.intPart == "0") {
		cdbg << "Passed string is empty (or just 0). Setting bigint to 0 instead" << NLC;
		this->setToZero();
		return;
	}

	std::string_view str = result.intPart;

	// Calculate the required number of limbs.
	const std::size_t limbCount = 1 + ( str.size() - 1 ) / LIMB_DIGITS;

	cdbg << "Calculated limb count: " << limbCount << NLC;

	// Resize storage once.
	this->m_lstDigits.resize(limbCount);

	// Convert decimal groups from least to most significant.
	for (limb_t& limb : this->m_lstDigits) {
		const std::size_t groupSize = std::min(str.size(), LIMB_DIGITS);

		limb = parseDecimalLimb(str.substr(str.size() - groupSize));

		str.remove_suffix(groupSize);
	}

	// Set the sign after successful magnitude construction.
	this->m_bNegative = result.negative;
}
