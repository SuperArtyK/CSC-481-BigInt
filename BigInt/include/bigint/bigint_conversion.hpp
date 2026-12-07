//
// Created by artyk on 12/6/26.
//

#ifndef CSC_481_BIGINT_BIGINT_CONVERSION_HPP
#define CSC_481_BIGINT_BIGINT_CONVERSION_HPP

#include "bigint_declaration.hpp"
#include <optional>


inline BigInt::operator bool() const noexcept {
	return !this->isZero();
}

template <std::integral T>
std::optional<T> BigInt::toInt() const noexcept {
	using U = std::remove_cv_t<T>;

	if constexpr (std::same_as<U, bool>) {
		return static_cast<bool>(*this);
	}
	else {
		using Work = std::common_type_t<
			limb_t,
			std::make_unsigned_t<U>
		>;

		const bool negative = this->isNegative();

		constexpr Work positiveLimit =
			static_cast<Work>(std::numeric_limits<U>::max());

		Work limit = positiveLimit;

		if constexpr (std::is_signed_v<U>) {
			if (negative) {
				limit = Work{0} - static_cast<Work>(
					std::numeric_limits<U>::min()
				);
			}
		}
		else {
			if (negative) {
				return std::nullopt;
			}
		}

		constexpr Work base = STORAGE_MASK;

		const Work limitQuotient = limit / base;
		const Work limitRemainder = limit % base;

		Work magnitude = 0;

		for (auto it = m_lstDigits.rbegin();
			 it != m_lstDigits.rend(); ++it) {
			const Work limb = *it;

			if (magnitude > limitQuotient ||
				(magnitude == limitQuotient &&
				 limb > limitRemainder)) {
				return std::nullopt;
				 }

			magnitude = magnitude * base + limb;
			 }

		if constexpr (std::is_signed_v<U>) {
			if (negative) {
				if (magnitude == limit) {
					return std::numeric_limits<U>::min();
				}

				return static_cast<U>(
					-static_cast<U>(magnitude)
				);
			}
		}

		return static_cast<U>(magnitude);
	}
}


#endif //CSC_481_BIGINT_BIGINT_CONVERSION_HPP
