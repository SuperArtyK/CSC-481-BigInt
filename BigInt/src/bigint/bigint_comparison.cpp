//
// Created by artyk on 12/2/26.
//

#include "bigint/bigint.hpp"


bool BigInt::operator==(const BigInt& b) const {
	return (this->m_bNegative == b.m_bNegative && this->m_lstDigits == b.m_lstDigits);
}

std::strong_ordering BigInt::operator<=>(const BigInt& b) const {
	
	
	
	
	
}