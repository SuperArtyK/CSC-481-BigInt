//
// Created by artyk on 11/1/26.
//

/// @file
/// @brief BigInt limb modification and normalization.

#include "bigint/bigint.hpp"
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>


bool BigInt::setLimb(const std::size_t index, const limb_t value) {
	if (index >= this->getLimbCount() && value == 0) {
		return true; // no-op
	}

	if (!this->setLimbRaw(index, value)) {
		return false;
	}

	cdbg << "Normalising after setting the limb value" << NLC;
	this->normalise();

	return true; // succeeded
}

bool BigInt::setLimbRaw(const std::size_t index, const limb_t value) {
	cdbg << "Setting limb at index " << index << " to value " << value << NLC;
	// value is more than what can be stored
	if constexpr (std::is_signed<limb_t>::value) {
		if (std::cmp_less(value, 0)) {
			cdbg << "Value is less than 0 (signed limb_t), failed" << NLC;
			return false;
		}
	}

	if (value > STORAGE_MAX) {
		cdbg << "Value is more then STORAGE_MAX, failed" << NLC;
		return false; // failed
	}

	if (index == std::numeric_limits<std::size_t>::max()) {
		throw std::length_error("BigInt limb index exceeds maximum storage size");
	}

	// index is larger than what can be stored
	if (index >= this->getLimbCount()) {
		cdbg << "Index is >= than current limb count " << this->getLimbCount() << "; resizing..." << NLC;
		this->m_lstDigits.resize(index + 1, 0);
	}

	this->m_lstDigits[index] = value;

	return true; // succeeded
}

void BigInt::normalise() {
	if (this->getLimbCount() == 0) {
		cdbg << "Bigint has no limbs, setting it to 0" << NLC;
		this->setToZero();
	}
#if DEBUGMODE
	if (this->getLimbCount() > 1 && this->getLastLimb() == 0) {
		cdbg << "Non-first limb equals to 0; launching the pop_back loop" << NLC;
	}
#endif


	while (this->getLimbCount() > 1 && this->getLastLimb() == 0) {
		this->m_lstDigits.pop_back();
	}

	if (this->getLimbCount() == 1 && this->getFirstLimb() == 0) {
		cdbg << "number's magnitude is zero; setting negativity to false (just in case lol)" << NLC;
		this->setNegative(false);
	}
}
