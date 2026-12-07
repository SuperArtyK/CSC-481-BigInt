//
// Created by artyk on 12/6/26.
//

#ifndef CSC_481_BIGINT_BIGINT_CONVERSION_HPP
#define CSC_481_BIGINT_BIGINT_CONVERSION_HPP

#include "bigint_declaration.hpp"


inline BigInt::operator bool() const noexcept {
	return !this->isZero();
}


#endif //CSC_481_BIGINT_BIGINT_CONVERSION_HPP
