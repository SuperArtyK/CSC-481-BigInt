//
// Created by artyk on 10/31/26.
//

/// @file
/// @brief Inline BigInt accessors, unary operators and internal decimal parsing.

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
	const auto fullLimbs =
		static_cast<std::uintmax_t>(this->getLimbCount() - 1);

	const auto leadingDigits =
		bigint::digitCount(this->getLastLimb());

	constexpr auto maxCount =
		std::numeric_limits<std::uintmax_t>::max();

	if (fullLimbs > (maxCount - leadingDigits) / LIMB_DIGITS) {
		return 0;
	}

	return fullLimbs * LIMB_DIGITS + leadingDigits;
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


inline bool BigInt::isEven() const noexcept {
	return this->getFirstLimb() % 2 == 0;
}

inline bool BigInt::isOdd() const noexcept {
	return !this->isEven();
}

inline int BigInt::sign() const noexcept {
	return (this->isZero()) ? 0 : (this->isNegative()) ? -1 : 1;
}

inline void BigInt::swap(BigInt& other) noexcept {
	this->m_lstDigits.swap(other.m_lstDigits);
	std::swap(this->m_bNegative, other.m_bNegative);
}

//why not
inline bool BigInt::isPositive() const noexcept {
	return !this->isNegative() && !this->isZero();
}

inline void BigInt::setNegative(const bool neg) {
	cdbg << "Setting negative to " << bigint::boolToString(neg);
	this->m_bNegative = neg;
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

	if (this->getDigitCount() > 20) {
		return this->toStringSci();
	}
	return this->toStringDec();
}


inline std::ostream& operator<<(std::ostream& os, const BigInt& value) {
	return os << value.toString();
}

inline std::istream& operator>>(std::istream& is, BigInt& value) {
	std::string token;

	if (!( is >> token )) {
		return is;
	}

	const auto validation = bigint::strIsNum(token);
	if (validation.status != bigint::StrValidation::ValStatus::Valid) {
		is.setstate(std::ios::failbit);
		return is;
	}

	BigInt parsed;
	parsed.copyFromValidString(validation);
	value = std::move(parsed);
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
		|| ( count == 1 && !this->isNegative() );
}

template <unsigned K>
constexpr limb_t BigInt::parseFixedDecimalDigits(const char* ptr) noexcept {
	if constexpr (K == 1) {
		return static_cast<limb_t>(ptr[0] - '0');
	}
	else {
		return parseFixedDecimalDigits<K - 1>(ptr) * 10
			+ static_cast<limb_t>(ptr[K - 1] - '0');
	}
}

[[nodiscard]] constexpr limb_t BigInt::parseDecimalLimb(const std::string_view str) noexcept {
	// Specialisation for full-width decimal limbs.
	if constexpr (LIMB_DIGITS == 18) {
		if (str.size() == LIMB_DIGITS) {
			const char* ptr = str.data();

			return parseFixedDecimalDigits<6>(ptr) * 1000000000000ULL
				+ parseFixedDecimalDigits<6>(ptr + 6) * 1000000ULL
				+ parseFixedDecimalDigits<6>(ptr + 12);
		}
	}

	// General conversion for partial limbs.
	limb_t value = 0;

	for (const char digit : str) {
		value = value * 10 + static_cast<limb_t>(digit - '0');
	}

	return value;
}

inline BigInt BigInt::getDigitCountExact() const {
	const auto nativeCount = this->getDigitCount();

	if (nativeCount != 0) {
		return BigInt(nativeCount);
	}

	BigInt count = this->getLimbCount() - 1;

	count *= LIMB_DIGITS;
	count += bigint::digitCount(this->getLastLimb());

	return count;
}

#endif //CSC_481_BIGINT_BIGINT_ACCESSORS_HPP
