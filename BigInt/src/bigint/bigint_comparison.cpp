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
	return (this->m_bNegative == b.m_bNegative && this->m_lstDigits == b.m_lstDigits);
}

// Damn, Jimmy, are those spaceship operators?
// Good eye, Tychus, we can use them to shorten the code we need to write
std::strong_ordering BigInt::operator<=>(const BigInt& b) const {
	if (this == &b) {
		return std::strong_ordering::equal; 
	}
	
	// Non-normalised numbers? Oh hell Jimmy, I don't care for that notion one bit
	if (!this->isNormalised() || !b.isNormalised()) {
		cdbg<<"Either of bigint's isn't normalised, ouch!"<<NLC;
		throw std::logic_error("Both BigInt's must be normalised");
	}
	
	//negativity first
	if (this->isNegative() != b.isNegative()) {
		return (this->isNegative()) ? std::strong_ordering::less : std::strong_ordering::greater;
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