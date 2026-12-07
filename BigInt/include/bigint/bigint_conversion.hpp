//
// Created by artyk on 12/6/26.
//

/// @file
/// @brief Implementations of BigInt conversions to native numeric types.

#ifndef CSC_481_BIGINT_BIGINT_CONVERSION_HPP
#define CSC_481_BIGINT_BIGINT_CONVERSION_HPP

#include "bigint_declaration.hpp"
#include <optional>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>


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

template <std::floating_point T>
std::optional<T> BigInt::toFloat() const {
    using U = std::remove_cv_t<T>;

    constexpr std::size_t maxDigits =
        std::numeric_limits<U>::max_exponent10 + 1;

    const auto digitCount = this->getDigitCount();

    // Reject magnitudes that cannot fit in the destination.
    if (digitCount == 0 || digitCount > maxDigits) {
        return std::nullopt;
    }

    const bool negative = this->isNegative();

    // At the decimal range boundary, check the exact value.
    if (digitCount == maxDigits) {
        if (negative
            ? *this < std::numeric_limits<U>::lowest()
            : *this > std::numeric_limits<U>::max()) {
            return std::nullopt;
        }
    }

    // Maximum magnitude digits and an optional minus sign.
    char buffer[maxDigits + 1];
    char* out = buffer;
    char* const end = buffer + sizeof(buffer);

    if (negative) {
        *out++ = '-';
    }

    const auto limbCount = this->getLimbCount();

    for (std::size_t i = limbCount; i > 0; --i) {
        const limb_t limb = this->getLimb(i - 1);

        // Every limb except the most significant must
        // occupy exactly LIMB_DIGITS decimal characters.
        if (i != limbCount) {
            const auto padding =
                LIMB_DIGITS - bigint::digitCount(limb);

            std::fill_n(out, padding, '0');
            out += padding;
        }

        const auto conversion = std::to_chars(out, end, limb);

        if (conversion.ec != std::errc{}) {
            throw std::runtime_error(
                "Failed to format BigInt magnitude"
            );
        }

        out = conversion.ptr;
    }

    U result{};

    const auto conversion = std::from_chars(
        buffer,
        out,
        result,
        std::chars_format::fixed
    );

    if (conversion.ec == std::errc::result_out_of_range) {
        return std::nullopt;
    }

    if (conversion.ec != std::errc{} || conversion.ptr != out) {
        throw std::runtime_error(
            "Failed to convert BigInt to floating-point value"
        );
    }

    if (!std::isfinite(result)) {
        return std::nullopt;
    }

    return result;
}

template <std::floating_point T>
inline std::optional<T> BigInt::toFloatExact() const {
	const auto result = this->toFloat<T>();

	if (!result || !(*this == *result)) {
		return std::nullopt;
	}

	return result;
}


#endif //CSC_481_BIGINT_BIGINT_CONVERSION_HPP
