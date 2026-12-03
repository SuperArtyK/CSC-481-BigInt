//
// Created by artyk on 12/2/26.
//

#ifndef CSC_481_BIGINT_BIGINT_COMPARISON_HPP
#define CSC_481_BIGINT_BIGINT_COMPARISON_HPP

#include "bigint_declaration.hpp"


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


#endif //CSC_481_BIGINT_BIGINT_COMPARISON_HPP
