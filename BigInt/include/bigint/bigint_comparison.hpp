//
// Created by artyk on 12/2/26.
//

/// @file
/// @brief Template implementations of BigInt numerical comparisons.

#ifndef CSC_481_BIGINT_BIGINT_COMPARISON_HPP
#define CSC_481_BIGINT_BIGINT_COMPARISON_HPP

#include "bigint_declaration.hpp"
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>

// this is all just a big and hacky mess

template <std::integral T>
std::strong_ordering BigInt::operator<=>(const T num) const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}

	// Compare signs.
	const bool negative = this->isNegative();

	bool numNegative = false;

	if constexpr (std::is_signed_v<T>) {
		numNegative = num < 0;
	}

	if (negative != numNegative) {
		return negative ? std::strong_ordering::less : std::strong_ordering::greater;
	}

	// Reject magnitudes exceeding the integral type's capacity.
	constexpr std::size_t maxLimbCount = 1 + ( std::numeric_limits<T>::digits10 / LIMB_DIGITS );

	const std::size_t count = this->getLimbCount();

	if (count > maxLimbCount) {
		return negative ? std::strong_ordering::less : std::strong_ordering::greater;
	}

	// Obtain the unsigned magnitude without signed overflow.
	using unsigned_t = std::common_type_t<
		limb_t,
		std::make_unsigned_t<decltype(+num)>
	>;

	unsigned_t unum = static_cast<unsigned_t>(num);

	if (numNegative) {
		unum = unsigned_t(0) - unum;
	}

	std::strong_ordering result = std::strong_ordering::equal;

	// Specialisation for integral types occupying at most one limb.
	if constexpr (maxLimbCount == 1) {
		result = this->getLastLimb() <=> unum;
	}
	// Specialisation for integral types occupying at most two limbs.
	else if constexpr (maxLimbCount == 2) {
		if (count == 1) {
			result = this->getLastLimb() <=> unum;
		}
		else {
			result = this->getLastLimb() <=> ( unum / STORAGE_MASK );

			if (result == 0) {
				result = this->getFirstLimb() <=> ( unum % STORAGE_MASK );
			}
		}
	}
	// General comparison for wider integral types.
	else {
		for (std::size_t i = 0; i < count - 1; ++i) {
			const auto iterResult = this->m_lstDigits[i] <=> ( unum % STORAGE_MASK );

			unum /= STORAGE_MASK;

			if (iterResult != 0) {
				result = iterResult;
			}
		}

		const auto lastResult = this->getLastLimb() <=> unum;

		if (lastResult != 0) {
			result = lastResult;
		}
	}

	// Reverse magnitude ordering for negative operands.
	return negative ? 0 <=> result : result;
}

template <std::integral T>
inline bool BigInt::operator==(const T num) const {
	return this->template operator<=><T>(num) == std::strong_ordering::equal;
}

// yipeee, more concepts
template <std::floating_point T>
std::partial_ordering BigInt::operator<=>(const T num) const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}


	// Handle non-finite values.
	if (!std::isfinite(num)) {
		if (std::isnan(num)) {
			return std::partial_ordering::unordered;
		}

		// infinity is always larger than an ordinary integer, duh
		return num < T{0}
			       ? std::partial_ordering::greater
			       : std::partial_ordering::less;
	}

	const bool negative = num < T{0};

	// Compare signs before performing decimal conversion.
	// Aaand then reject magnitudes exceeding the floating-point type's capacity.
	constexpr std::size_t maxLimbCount = 1 + std::numeric_limits<T>::max_exponent10 / LIMB_DIGITS;
	const bool lhsNegative = this->isNegative();

	if (lhsNegative != negative || this->getLimbCount() > maxLimbCount) {
		return lhsNegative
			       ? std::partial_ordering::less
			       : std::partial_ordering::greater;
	}

	// Separate integer and fractional magnitudes.
	const T magnitude = std::abs(num);

	// we're too close to 0! 
	if (magnitude < T{1}) {
		if (!this->isZero()) {
			return negative
				       ? std::partial_ordering::less
				       : std::partial_ordering::greater;
		}
		return T{0} <=> magnitude;
	}
	const T integerPart = std::trunc(magnitude);
	const bool hasFraction = magnitude != integerPart;

	// Convert the integer magnitude to decimal digits.
	// yep ripped straight from copyFromFloat
	char fltnum[std::numeric_limits<T>::max_exponent10 + 3];

	const auto conversion = std::to_chars(
		fltnum,
		fltnum + sizeof( fltnum ),
		integerPart,
		std::chars_format::fixed,
		0
	);

	if (conversion.ec != std::errc{}) {
		throw std::runtime_error("Failed to convert floating-point magnitude");
	}
	// hackhack :3 just paste it all into the string comparison function, lol
	return this->compareDecimalString(
		std::string_view(fltnum, conversion.ptr),
		negative,
		hasFraction
	);
}

template <std::floating_point T>
bool BigInt::operator==(const T num) const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}

	// Reject non-finite values.
	// we're 100% sure that we won't be NaN
	// and 1000% sure that we won't ever be infinite. unless you have like 2terabytes of ram or something
	if (!std::isfinite(num)) {
		return false;
	}

	const bool negative = num < T{0};

	constexpr std::size_t maxLimbCount = 1 + std::numeric_limits<T>::max_exponent10 / LIMB_DIGITS;

	// Reject different signs and excessive BigInt magnitudes.
	if (this->isNegative() != negative || this->getLimbCount() > maxLimbCount) {
		return false;
	}

	// Reject nonzero fractional values.
	const T magnitude = std::abs(num);

	if (magnitude < T{1}) {
		return magnitude == T{0} && this->isZero();
	}

	if (magnitude != std::trunc(magnitude)) {
		return false;
	}

	// Convert the integer magnitude to decimal digits.
	char fltnum[std::numeric_limits<T>::max_exponent10 + 3];

	const auto conversion = std::to_chars(
		fltnum,
		fltnum + sizeof( fltnum ),
		magnitude,
		std::chars_format::fixed,
		0
	);

	if (conversion.ec != std::errc{}) {
		throw std::runtime_error("Failed to convert floating-point magnitude");
	}

	return this->compareDecimalString(
		std::string_view(fltnum, conversion.ptr),
		negative,
		false
	) == 0;
}


#endif //CSC_481_BIGINT_BIGINT_COMPARISON_HPP
