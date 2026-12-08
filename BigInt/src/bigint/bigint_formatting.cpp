/// @file
/// @brief BigInt exact decimal and scientific formatting.

#include "bigint/bigint.hpp"
#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

void BigInt::writeDecimalDigits(char* destination, std::size_t count) const {
	char buffer[LIMB_DIGITS];
	const std::size_t limbCount = this->getLimbCount();

	for (std::size_t i = limbCount; i > 0 && count > 0; --i) {
		const auto conversion = std::to_chars(
			buffer, buffer + sizeof( buffer ), this->getLimb(i - 1)
		);
		if (conversion.ec != std::errc{}) {
			throw std::runtime_error("Failed to format BigInt limb");
		}

		const auto length = static_cast<std::size_t>(conversion.ptr - buffer);

		if (i != limbCount) {
			const auto padding = std::min(LIMB_DIGITS - length, count);
			std::fill_n(destination, padding, '0');
			destination += padding;
			count -= padding;
		}

		const auto copied = std::min(length, count);
		std::copy_n(buffer, copied, destination);
		destination += copied;
		count -= copied;
	}
}

std::string BigInt::toStringDec() const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}

	if (this->isZero()) {
		return "0";
	}

	//idkman, I wish I could just specify the size withouth the char
	std::string result;
	const auto digitCount = this->getDigitCount();
	const std::size_t signOffset = this->isNegative() ? 1 : 0;
	if (digitCount == 0 || digitCount > result.max_size() - signOffset) {
		throw std::length_error("BigInt decimal representation exceeds string capacity");
	}

	const auto count = static_cast<std::size_t>(digitCount);
	result.resize(signOffset + count);
	if (signOffset != 0) {
		result[0] = '-';
	}
	this->writeDecimalDigits(result.data() + signOffset, count);
	return result;
}

std::string BigInt::toStringSci(const std::size_t maxSigDig, const bool pad) const {
	if (!this->isNormalised()) {
		throw std::logic_error("BigInt must be normalised");
	}

	if (maxSigDig == 0) {
		throw std::invalid_argument("Precision must be positive");
	}

	const auto digCount = this->getDigitCount();
	if (digCount == 0) {
		throw std::length_error("BigInt digit count exceeds native range");
	}
	const bool needsRounding = digCount > maxSigDig;
	const std::size_t signOffset = this->isNegative() ? 1 : 0;
	std::string result;

	if (this->isZero() || !needsRounding) {
		// All digits are needed, so use the existing exact conversion.
		result = this->toStringDec();
	}
	else {
		// Only the first maxSigDig digits and one rounding digit are needed.
		// Reserve room for the sign and rounding digit before forming maxSigDig + 1.
		// Later punctuation and exponent appends retain the string's own capacity checks.
		if (maxSigDig >= result.max_size() - signOffset) {
			throw std::length_error("BigInt scientific mantissa exceeds string capacity");
		}
		const std::size_t count = maxSigDig + 1;
		result.resize(signOffset + count);
		if (signOffset != 0) {
			result[0] = '-';
		}
		this->writeDecimalDigits(result.data() + signOffset, count);
	}

	// Special handling for zero.
	if (result == "0") {
		if (maxSigDig > 1) {
			result.push_back('.');
			result.append(maxSigDig - 1, '0');
		}

		return result + "e+0";
	}

	std::uintmax_t exponent = digCount - 1;

	if (needsRounding) {
		// Save the first discarded digit before truncating.
		const char roundingDigit = result[signOffset + maxSigDig];
		result.resize(signOffset + maxSigDig);

		// Round to nearest, with ties away from zero.
		if (roundingDigit >= '5') {
			std::size_t i = result.size();

			while (i > signOffset && result[i - 1] == '9') {
				result[--i] = '0';
			}

			if (i == signOffset) {
				// Carry through every retained digit increases the exponent from digCount - 1
				// to digCount, which is still within the checked native digit-count range.
				result[signOffset] = '1';
				++exponent;
			}
			else {
				++result[i - 1];
			}
		}

		// Strip trailing zeros only when digits were discarded.
		if (!pad) {
			while (result.size() > signOffset + 1 && result.back() == '0') {
				result.pop_back();
			}
		}
	}
	else if (pad) {
		result.append(maxSigDig - static_cast<std::size_t>(digCount), '0');
	}

	if (result.size() > signOffset + 1) {
		result.insert(signOffset + 1, 1, '.');
	}

	result += "e+";
	result += std::to_string(exponent);
	return result;
}
