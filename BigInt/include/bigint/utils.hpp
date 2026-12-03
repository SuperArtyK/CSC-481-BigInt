//
// Created by artyk on 10/30/26.
//

#ifndef CSC_481_BIGINT_UTILS_HPP
#define CSC_481_BIGINT_UTILS_HPP

#include <cstdio>
#include <iostream>
#include <concepts>
#include <cinttypes>
#include <cmath>
#include <limits>
#include <type_traits>
#include <string_view>
#include <cstddef>

// if debugmode wasn't defiend prior to inclusion of the utils, subtitute our own, and allow debug mode.
// Will probably change it later
#ifndef DEBUGMODE
/// @brief Macro to toggle the debug functionality in the library
/// @note That includes debug output/printing
#define DEBUGMODE 0
#endif

/// @brief Macro for quick typing of the new character symbol
#define NLC '\n'

/// @brief Macro for quick typing of the new character c-string
#define NLS "\n"

/// @brief Macro for the check **(dividend % divisor) == 0**.
/// @param dividend The dividend of the operation
/// @param divisor The divisor of the operation
#define mod0(dividend, divisor) (!( (dividend) % (divisor) ))

/// @brief Writes diagnostic messages to std::cout when debugging is enabled.
/// @note Use with stream insertion syntax, as a standalone statement.
/// @note Prefixes enabled messages with the source file, function, and line.
/// @note When DEBUGMODE is 0, streamed expressions are not evaluated at runtime.
/// @note Streamed expressions must still be valid C++ even when debugging is disabled.
/// @note Does not append a newline; the caller must provide one if needed.
/// @see DEBUGMODE
/// @see bigint::debugStream()
#define cdbg \
	if constexpr (DEBUGMODE == 0) {} \
	else ::bigint::debugStream(__FILE__, __func__, __LINE__)

/// @brief Namespace that contains all mathematical and utility functions for the BigInt library and class
namespace bigint {
	struct StrValidation {
		enum class ValStatus : int {
			Valid,
			Empty,
			Invalid,
		};

		std::string_view intPart{};
		std::string_view decPart{};

		ValStatus status = ValStatus::Invalid;
		bool negative = false;
	};

	/// @brief Converts a boolean to its lowercase text representation.
	/// @param val Boolean value to convert.
	/// @return "true" or "false" as a string view.
	constexpr std::string_view boolToString(const bool val) noexcept {
		return ( val ) ? "true" : "false";
	}


	/// @brief Checks whether a value lies within the specified bounds.
	/// @tparam inclusive Whether to include the endpoints. Defaults to true.
	/// @tparam T Type of the lower and upper bounds.
	/// @tparam Y Type of the value being checked.
	/// @param low Lower bound.
	/// @param high Upper bound.
	/// @param val Value to check.
	/// @return True if the value satisfies the selected range condition.
	/// @note Assumes the lower bound does not exceed the upper bound.
	template <bool inclusive = true, typename T, typename Y>
	constexpr bool isInRange(const T& low, const T& high, const Y& val) {
		if constexpr (inclusive) {
			if (val < low || val > high) {
				return false;
			}
		}
		else {
			if (val <= low || val >= high) {
				return false;
			}
		}
		return true;
	}


	/// @brief Checks whether a character is an ASCII decimal digit.
	/// @param val Character to inspect.
	/// @return True for characters '0' through '9'; false otherwise.
	/// @note Does not use locale-dependent character classification.
	constexpr bool charIsNum(const char val) noexcept {
		return isInRange<true, char, char>('0', '9', val);
	}


	/// @brief Removes leading and trailing ASCII spaces and horizontal tabs.
	/// @param str String view to trim.
	/// @return A view of the trimmed input, or an empty view if no characters remain.
	/// @note Does not remove embedded whitespace or modify the input.
	/// @note The returned view does not own the original character storage.
	constexpr std::string_view trimWhitespace(const std::string_view str) noexcept {
		//constexpr std::string_view whitespace = " \t\n\r\f\v";
		constexpr std::string_view whitespace = " \t";

		const auto first = str.find_first_not_of(whitespace);
		if (first == std::string_view::npos)
			return {};

		const auto last = str.find_last_not_of(whitespace);
		return str.substr(first, last - first + 1);
	}

	/// @brief Writes a diagnostic prefix and returns the standard output stream.
	/// @param file Source file containing the diagnostic statement.
	/// @param function Name of the calling function.
	/// @param line Source line containing the diagnostic statement.
	/// @return Reference to std::cout after writing the prefix.
	/// @note Always writes the prefix when called; debug-mode control is handled by cdbg.
	/// @note Does not append a newline.
	/// @see cdbg
	inline std::ostream& debugStream(
		const char* file,
		const char* function,
		int line
	) {
		return std::cout
			<< "[DEBUG] [" << file << "] ["
			<< function << "()::" << line
			<< "] -> ";
	}

	/// @brief Validates a decimal numeric string and identifies its components.
/// @param str String view to validate.
/// @return Validation status, integer and fractional digit views, and sign metadata.
/// @note Accepts an optional sign, decimal point, and surrounding ASCII spaces or tabs. At least one decimal digit is required.
/// @note Empty or space/tab-only input returns ValStatus::Empty. Other malformed input returns ValStatus::Invalid.
/// @note Returned digit views exclude the sign and decimal point. They retain leading zeroes and may individually be empty.
/// @note The returned views reference the original input storage. They remain valid only while that storage remains valid.
	inline StrValidation strIsNum(std::string_view str) noexcept {
		StrValidation result;

		str = trimWhitespace(str);

		if (str.empty()) {
			return {.status = StrValidation::ValStatus::Empty};
		}

		// Process the optional sign.
		switch (str.front()) {
		case '-':
			result.negative = true;
			[[fallthrough]];
		case '+':
			str.remove_prefix(1);
			break;
		default:
			break;
		}

		if (str.empty()) {
			return {};
		}

		// Skip leading integer zeros.
		std::size_t i = 0;

		while (i < str.size() && str[i] == '0') {
			++i;
		}

		const std::size_t intStart = i;

		// Validate the remaining integer digits.
		while (i < str.size() && charIsNum(str[i])) {
			++i;
		}

		const std::size_t intEnd = i;

		// Validate the fractional portion and determine its
		// significant boundary.
		std::size_t decStart = str.size();
		std::size_t decEnd = decStart;

		if (i < str.size()) {
			if (str[i] != '.') {
				return {};
			}

			decStart = ++i;
			decEnd = decStart;

			for (; i < str.size(); ++i) {
				if (!charIsNum(str[i])) {
					return {};
				}

				if (str[i] != '0') {
					decEnd = i + 1;
				}
			}
		}

		// At least one decimal digit must be present.
		if (intEnd == 0 && decStart == str.size()) {
			return {};
		}

		// Prepare the canonical integer portion.
		if (intStart != intEnd) {
			result.intPart = str.substr(intStart, intEnd - intStart);
		}
		else if (intEnd != 0) {
			result.intPart = str.substr(intEnd - 1, 1);
		}
		else {
			result.intPart = "0";
		}

		// Prepare the fractional portion without trailing zeros.
		result.decPart = str.substr(decStart, decEnd - decStart);

		// Canonicalise negative zero.
		if (result.intPart == "0" && result.decPart.empty()) {
			result.negative = false;
		}

		result.status = StrValidation::ValStatus::Valid;

		return result;
	}

	/// @brief Counts the decimal digits needed to represent an integer's magnitude.
/// @tparam T A bounded integer type with specialized std::numeric_limits.
/// @param value Integer value to inspect.
/// @return Number of decimal digits, excluding the sign. Zero has one digit.
/// @note Supports signed minimum values without negating them.
	template <typename T>
		requires (
			std::numeric_limits<std::remove_cv_t<T>>::is_specialized &&
			std::numeric_limits<std::remove_cv_t<T>>::is_integer &&
			std::numeric_limits<std::remove_cv_t<T>>::is_bounded
		)
	[[nodiscard]] constexpr std::size_t digitCount(T value) noexcept {
		using V = std::remove_cv_t<T>;
		using Limits = std::numeric_limits<V>;

		if constexpr (std::same_as<V, bool>) {
			return 1;
		}
		else {
			V x = value;

			// Normalize signed values to negative.
			if constexpr (Limits::is_signed) {
				if (x > V{0}) {
					x = -x;
				}
			}

			// Determine the maximum decimal digit count
			// entirely at compile time.
			constexpr std::size_t maxDigits = [] {
				V bound = [] {
					if constexpr (Limits::is_signed) {
						return Limits::lowest();
					}
					else {
						return Limits::max();
					}
				}();

				std::size_t n = 1;

				while (( bound /= 10 ) != 0) {
					++n;
				}

				return n;
			}();

			// Generate a binary search tree at compile time.
			const auto search =
				[&]<std::size_t lo, std::size_t hi>(
				auto&& self
			) -> std::size_t {
				if constexpr (lo == hi) {
					return lo;
				}
				else {
					constexpr std::size_t mid =
						lo + ( hi - lo + 1 ) / 2;

					// Generate the threshold at compile time.
					constexpr V threshold = [](std::size_t digits) {
						V power = V{1};

						if constexpr (Limits::is_signed) {
							power = -power;
						}

						for (std::size_t i = 1; i < digits; ++i) {
							power = static_cast<V>(power * 10);
						}

						return power;
					}(mid);

					if constexpr (Limits::is_signed) {
						return x <= threshold
							       ? self.template operator()<mid, hi>(self)
							       : self.template operator()<lo, mid - 1>(self);
					}
					else {
						return x >= threshold
							       ? self.template operator()<mid, hi>(self)
							       : self.template operator()<lo, mid - 1>(self);
					}
				}
			};

			return search.template operator()<1, maxDigits>(search);
		}
	}
}


#endif //CSC_481_BIGINT_UTILS_HPP
