/// @file
/// @brief Shared inline decimal parsing, display and stream operations.

#ifndef CSC_481_BIGINT_BIGINT_DECIMAL_HPP
#define CSC_481_BIGINT_BIGINT_DECIMAL_HPP

#include "bigint_declaration.hpp"
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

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

#endif //CSC_481_BIGINT_BIGINT_DECIMAL_HPP
