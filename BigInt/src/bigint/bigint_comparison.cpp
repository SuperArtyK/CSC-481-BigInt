//
// Created by artyk on 12/2/26.
//

#include "bigint/bigint.hpp"


bool BigInt::operator==(const BigInt& b) const {
	return (this->m_bNegative == b.m_bNegative && this->m_lstDigits == b.m_lstDigits);
}

// Damn, Jimmy, are those spaceship operators?
// Good eye, Tychus, we can use them to shorten the code we need to write
std::strong_ordering BigInt::operator<=>(const BigInt& b) const {
	
	if (!this->isNormalised() || !b.isNormalised()) {
		throw std::logic_error("Both BigInt's must be normalised");
	}
	
	
	//negativity first
	if (this->isNegative() != b.isNegative()) {
		return (this->isNegative()) ? std::strong_ordering::less : std::strong_ordering::greater;
	}
	
	//now digit length
	std::strong_ordering result = this->getLimbCount() <=> b.getLimbCount();
	
	if (result == 0) {
		for (std::size_t i = this->getLimbCount() - 1; i-- > 0;) {
			result = this->m_lstDigits[i] <=> b.m_lstDigits[i];
			
			if (result != 0) {
				break;
			}
		}
	}
	
	if (this->isNegative()) {
		return 0 <=> result;
	}
	return result;
	
}