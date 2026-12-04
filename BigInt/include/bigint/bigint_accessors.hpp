//
// Created by artyk on 10/31/26.
//

#ifndef CSC_481_BIGINT_BIGINT_ACCESSORS_HPP
#define CSC_481_BIGINT_BIGINT_ACCESSORS_HPP

#include "bigint_declaration.hpp"


inline void BigInt::setToZero(const bool shrink) {
	this->clear(shrink);
	cdbg << "Setting to 0: limb 0 is now 0; negative = " << bigint::boolToString(this->m_bNegative) << NLC;
	this->m_lstDigits.push_back(0);
}

inline std::size_t BigInt::getLimbCount() const noexcept {
	return this->m_lstDigits.size();
}

inline std::uintmax_t BigInt::getDigitCount() const noexcept {
	if (this->getLimbCount() > LIMB_DIGITCOUNT_MAX) {
		return 0;
	}
	return ( this->getLimbCount() - 1 ) * LIMB_DIGITS + bigint::digitCount(this->getLastLimb());
}

inline limb_t BigInt::getLimb(const std::size_t index) const noexcept {
	if (index >= this->m_lstDigits.size()) {
		return 0;
	}
	return this->m_lstDigits[index];
}

inline limb_t BigInt::getLastLimb() const noexcept {
	return this->m_lstDigits.back();
}

inline limb_t BigInt::getFirstLimb() const noexcept {
	return this->m_lstDigits.front();
}

inline bool BigInt::isNegative() const noexcept {
	return this->m_bNegative;
}

inline bool BigInt::isZero() const noexcept {
	return this->getLimbCount() == 1 && this->getFirstLimb() == 0;
}

inline void BigInt::setNegative(const bool neg) {
	cdbg << "Setting negative to " << bigint::boolToString(neg);
	this->m_bNegative = neg;
}

inline BigInt::operator bool() const noexcept {
	return !this->isZero();
}

inline BigInt& BigInt::negate() {
	if (!this->isZero()) {
		this->m_bNegative = !this->m_bNegative;
	}
	return *this;
}

inline BigInt BigInt::operator+() const {
	return *this;
}

inline BigInt BigInt::operator-() const {
	BigInt temp = *this;
	temp.negate();
	return temp;
}


inline std::string BigInt::toString() const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}
	
	if (this->getDigitCount()>20) {
		return this->toStringSci();
	}
	return this->toStringDec();
}


inline std::ostream& operator<<(std::ostream& os, const BigInt& value) {
	return os << value.toString();
}

inline std::istream& operator>>(std::istream& is, BigInt& value) {
	std::string token;

	if (!(is >> token)) {
		return is;
	}

	try {
		BigInt parsed{std::string_view{token}};
		value = std::move(parsed);
	}
	catch (const std::invalid_argument&) {
		is.setstate(std::ios::failbit);
	}

	return is;
}

inline void BigInt::clear(const bool shrink) {
	cdbg << "Clearing the bigint; shrinking = " << bigint::boolToString(shrink) << NLC;
	this->m_lstDigits.clear();
	if (shrink) {
		this->m_lstDigits.shrink_to_fit();
	}
	this->m_bNegative = false;
}

inline bool BigInt::isNormalised() const noexcept {
	const auto count = this->getLimbCount();

	if (count == 0) {
		return false;
	}

	return this->getLastLimb() != 0
		|| (count == 1 && !this->isNegative());
}

constexpr limb_t BigInt::parseDecimalLimb(const std::string_view str) noexcept {
	limb_t value = 0;

	for (const char digit : str) {
		value = value * 10 + static_cast<limb_t>(digit - '0');
	}

	return value;
}


#endif //CSC_481_BIGINT_BIGINT_ACCESSORS_HPP



