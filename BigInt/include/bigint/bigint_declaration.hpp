//
// Created by artyk on 10/31/26.
//

/// @file
/// @brief BigInt class declaration.

#ifndef CSC_481_BIGINT_BIGINT_DECLARATION_HPP
#define CSC_481_BIGINT_BIGINT_DECLARATION_HPP

#include "bigint_config.hpp"
#include "utils.hpp"
#include <cinttypes>
#include <climits>
#include <concepts>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <exception>
#include <istream>
#include <limits>
#include <ostream>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <type_traits>
#include <compare>
#include <optional>

namespace bigint_test {
	struct Inspector;
}

namespace bigint {
	struct DivModResult;
}


/// @brief Signed arbitrary-precision integer backed by decimal magnitude limbs.
/// @details Limbs are stored least significant first in base STORAGE_MASK, with a separate sign flag.
/// Each limb is in the range [0, STORAGE_MAX]. Normalized values have nonempty storage and no redundant
/// most significant zero limbs; zero has one zero limb and a nonnegative sign.
/// @par Representation and normalization
/// A valid object may contain empty storage, redundant high zero limbs or negative zero.
/// Such representations need not be normalized until a numerical operation requires it.
/// All BigInt operands of a normalization-dependent operation must satisfy its preconditions;
/// checks are not guaranteed, and violating a precondition places the operation outside the contract.
/// Copying, moving and swapping transfer the stored representation without normalization.
/// Magnitude is limited by available resources and container capacity, not a fixed decimal digit count.
///
/// @par Exception guarantees
/// Documented input/domain rejections preserve the exact stored limbs and sign of existing objects.
/// Allocation, capacity and other resource failures may leave an existing object with a changed value,
/// sign or normalization state, including empty storage, but it remains valid, destructible and assignable.
/// Restore normalization before numerical use; restoration itself may allocate or throw.
/// A failed constructor yields no destination object. A return-value construction can also fail after
/// a modifying operation has already changed its operand.
/// @ref DEBUGMODE enables diagnostic output independently of numerical validation. Enabled diagnostics
/// may throw stream exceptions before validation or during mutation; such failures provide at least
/// the basic guarantee for existing objects, with stronger guarantees where explicitly documented.
///
/// @par Operand categories
/// Arithmetic uses a BigInt left operand. Native integral right operands convert exactly;
/// finite floating-point right operands convert implicitly by truncation toward zero.
/// Decimal text requires explicit BigInt construction. Nonfinite floating-point conversion is rejected.
/// Comparisons support either operand order and compare the actual numerical value, including nonzero
/// fractional digits, without truncating floating-point or decimal-text operands.
/// BigInt and integral comparisons use strong ordering; floating-point and text comparisons use partial
/// ordering to represent NaN and invalid text. Unordered comparisons make equality and relational operators
/// false and inequality true.
/// Shifts accept normalized BigInt counts or implicitly converted integral counts, with no native-width
/// limit on the complete count. Negative counts are rejected; floating-point and textual counts are unsupported.
/// @see limb_t
/// @see LIMB_DIGITS
/// @see normalise()
class BigInt {
public:
	/// @brief Constructs canonical zero.
	BigInt();

	/// @brief Copies the exact stored representation.
	/// @param bint Source object; normalization is not required.
	/// @note Copies the limbs and sign, including empty or non-normalized representations; storage is independent.
	/// @note Allocation failures may propagate.
	BigInt(const BigInt& bint);

	/// @brief Moves the stored representation without normalization.
	/// @param bint Source object.
	/// @note After a successful move, the destination has the source's pre-move limbs and sign.
	/// The source remains valid, copyable and assignable, but its remaining representation and value are unspecified.
	/// @note Nonthrowing only if diagnostics are disabled and storage move construction is nonthrowing.
	/// @warning With diagnostics enabled, output may throw after storage has been transferred.
	/// The source then remains valid but its previous representation need not be preserved.
	BigInt(BigInt&& bint) noexcept(
		DEBUGMODE == 0 && std::is_nothrow_move_constructible_v<std::deque<limb_t>>
	);

	/// @brief Constructs a normalized BigInt from an integral value.
	/// @tparam T Integral operand type.
	/// @param num Value to convert exactly.
	template <std::integral T>
	BigInt(const T num);

	/// @brief Constructs a normalized BigInt from a floating-point value.
	/// @tparam T Floating-point operand type.
	/// @param num Value to convert by truncation toward zero.
	/// @throws std::domain_error If num is NaN or infinity.
	/// @throws std::runtime_error If decimal formatting fails.
	/// @note Conversion uses the actual received floating-point value, not an idealized decimal value.
	template <std::floating_point T>
	BigInt(const T num);

	/// @brief Constructs a BigInt from decimal numeric text.
	/// @param str Decimal text to convert.
	/// @throws std::invalid_argument If the nonempty text is malformed.
	/// @note Fractional digits are truncated toward zero.
	/// @note Empty or space/tab-only input produces canonical zero.
	/// @note Successful conversion produces a normalized representation.
	/// @note See bigint::strIsNum() for the accepted grammar: optional sign, one optional decimal point,
	/// at least one digit and optional surrounding ASCII spaces/tabs; exponent notation is not accepted.
	/// @see bigint::strIsNum()
	/// @see BigInt::copyFromString()
	explicit BigInt(const std::string_view str);

	/// @brief Copies the exact stored representation, without normalization.
	/// @param bint Source object; normalization is not required.
	/// @return Reference to this object.
	/// @note Either object may be non-normalized or empty. Self-copy preserves the exact representation.
	/// @note A resource failure may leave the destination changed or non-normalized.
	BigInt& operator=(const BigInt& bint);

	/// @brief Moves the stored representation without normalization.
	/// @param bint Source object.
	/// @return Reference to this object.
	/// @note Either object may be non-normalized or empty. On successful ordinary moves the destination has
	/// the source's pre-move representation; the source's remaining representation is unspecified.
	/// @note Self-move preserves the exact representation even if diagnostic output fails.
	/// @note Nonthrowing with diagnostics disabled. Enabled diagnostic output may throw before mutation.
	BigInt& operator=(BigInt&& bint) noexcept(DEBUGMODE == 0);

	/// @brief Replaces the value with a normalized integral value.
	/// @tparam T Integral operand type.
	/// @param num Value to assign exactly.
	/// @return Reference to this object.
	/// @note The destination need not be normalized. Resource failures follow the class exception contract.
	template <std::integral T>
	BigInt& operator=(const T num);

	/// @brief Replaces the value with the integer part of a floating-point value.
	/// @tparam T Floating-point operand type.
	/// @param num Value to convert by truncation toward zero.
	/// @return Reference to this object.
	/// @throws std::domain_error If num is NaN or infinity.
	/// @throws std::runtime_error If decimal formatting fails.
	/// @note The destination need not be normalized. Rejection of nonfinite values leaves its representation
	/// unchanged; successful assignment normalizes it. Resource failures follow the class exception contract.
	template <std::floating_point T>
	BigInt& operator=(const T num);

	/// @brief Replaces the value with the integer part of decimal numeric text.
	/// @param str Text to convert.
	/// @return Reference to this object.
	/// @throws std::invalid_argument If nonempty text is malformed.
	/// @note Fractional digits are truncated toward zero; empty or space/tab-only text produces canonical zero.
	/// @note The destination need not be normalized. Invalid input preserves the previous representation;
	/// successful assignment normalizes it. Resource failures follow the class exception contract.
	/// @see bigint::strIsNum()
	BigInt& operator=(const std::string_view str);

	/// @brief Adds rhs to this BigInt in place.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized sum.
	/// @note Self-addition is supported.
	/// @note Resource failures may leave this BigInt non-normalized or with a changed value.
	BigInt& operator+=(const BigInt& rhs);

	/// @brief Calculates the exact sum of two BigInt values.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized sum; neither operand is modified.
	[[nodiscard]] BigInt operator+(const BigInt& rhs) const;

	/// @brief Subtracts rhs from this BigInt in place.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized difference.
	/// @note Self-subtraction produces canonical zero.
	/// @note Resource failures may leave this BigInt non-normalized or with a changed value.
	BigInt& operator-=(const BigInt& rhs);

	/// @brief Calculates the exact difference of two BigInt values.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized difference; neither operand is modified.
	[[nodiscard]] BigInt operator-(const BigInt& rhs) const;

	/// @brief Increments this BigInt by one.
	/// @pre The BigInt is normalized.
	/// @return Reference to this BigInt containing the normalized incremented value.
	/// @note Resource failures may leave this BigInt non-normalized or with a changed value.
	inline BigInt& operator++();

	/// @brief Increments this BigInt by one, returning its previous value.
	/// @pre The BigInt is normalized.
	/// @return Independent, normalized copy of the original value.
	/// @note The unnamed int parameter distinguishes postfix from prefix increment.
	/// @note Resource failures may leave this BigInt non-normalized or with a changed value.
	inline BigInt operator++(int);

	/// @brief Decrements this BigInt by one.
	/// @pre The BigInt is normalized.
	/// @return Reference to this BigInt containing the normalized decremented value.
	/// @note Resource failures may leave this BigInt non-normalized or with a changed value.
	inline BigInt& operator--();

	/// @brief Decrements this BigInt by one, returning its previous value.
	/// @pre The BigInt is normalized.
	/// @return Independent, normalized copy of the original value.
	/// @note The unnamed int parameter distinguishes postfix from prefix decrement.
	/// @note Resource failures may leave this BigInt non-normalized or with a changed value.
	inline BigInt operator--(int);

	/// @brief Multiplies this BigInt by rhs in place.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized product.
	/// @throws std::length_error If intermediate product storage exceeds container capacity.
	/// @note Self-multiplication is supported.
	BigInt& operator*=(const BigInt& rhs);

	/// @brief Calculates the exact product of two BigInt values.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized product; neither operand is modified.
	/// @throws std::length_error If intermediate product storage exceeds container capacity.
	[[nodiscard]] BigInt operator*(const BigInt& rhs) const;

	///@brief calculates the exact factorial of one BigInt value
	[[nodiscard]] BigInt factorial() const;

	/// @brief Divides this BigInt by rhs in place, truncating toward zero.
	/// @param rhs Divisor.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized quotient.
	/// @throws std::domain_error If rhs is zero; this BigInt remains unchanged.
	/// @note Self-division of a nonzero value produces one.
	BigInt& operator/=(const BigInt& rhs);

	/// @brief Calculates the integer quotient of two BigInt values.
	/// @param rhs Divisor.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized quotient truncated toward zero; neither operand is modified.
	/// @throws std::domain_error If rhs is zero.
	[[nodiscard]] BigInt operator/(const BigInt& rhs) const;

	/// @brief Replaces this BigInt with its remainder after division by rhs.
	/// @param rhs Divisor.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized remainder.
	/// @throws std::domain_error If rhs is zero; this BigInt remains unchanged.
	/// @note A nonzero remainder has the sign of the original dividend. Self-remainder of a nonzero value produces zero.
	BigInt& operator%=(const BigInt& rhs);

	/// @brief Calculates the integer remainder after division by rhs.
	/// @param rhs Divisor.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized remainder; neither operand is modified.
	/// @throws std::domain_error If rhs is zero.
	/// @note A nonzero remainder has the sign of the dividend; the quotient truncates toward zero.
	[[nodiscard]] BigInt operator%(const BigInt& rhs) const;

	/// @brief Replaces the representation with canonical zero.
	/// @param shrink If true, requests release of unused storage.
	/// @note On allocation or capacity failure the object may be left non-normalized or empty.
	inline void setToZero(const bool shrink = false);

	/// @brief Returns the number of stored limbs.
	/// @return Stored limb count, including redundant leading zero limbs; may be zero.
	[[nodiscard]] inline std::size_t getLimbCount() const noexcept;

	/// @brief Returns the maximum supported limb count.
	/// @return Maximum number of limbs supported by the underlying container.
	/// @note Does not guarantee that sufficient memory is available.
	/// @see BigInt::getLimbCount()
	[[nodiscard]] inline std::size_t getMaxLimbCount() const noexcept;

	/// @brief Counts the decimal digits of the magnitude, excluding the sign.
	/// @pre The BigInt is normalized.
	/// @return Exact decimal digit count, or zero if the count
	/// exceeds the range of std::uintmax_t.
	/// @note Mathematical zero has one decimal digit.
	/// @note Constant time with respect to the source magnitude.
	/// @see BigInt::getDigitCountExact()
	[[nodiscard]] inline std::uintmax_t getDigitCount() const noexcept;

	/// @brief Counts the decimal digits without native integer range limitations.
	/// @pre The BigInt is normalized.
	/// @return Normalized, positive BigInt containing the exact decimal digit count.
	/// @note The sign of the source value is excluded from the count.
	/// @note Mathematical zero has one decimal digit.
	/// @note Uses native arithmetic when the digit count is representable
	/// in std::uintmax_t, and arbitrary-precision arithmetic otherwise.
	/// @note Constant time with respect to the source magnitude.
	/// @note Constructing the result may allocate, even on the native fast path.
	/// @see BigInt::getDigitCount()
	[[nodiscard]] inline BigInt getDigitCountExact() const;

	/// @brief Retrieves the limb value at the given index, 0-based
	/// @param index Zero-based limb index, least significant first.
	/// @note If the index is outside of the bigint's range, returns a 0
	/// @return limb_t value of the limb at the specified index
	[[nodiscard]] inline limb_t getLimb(const std::size_t index) const noexcept;

	/// @brief Retrieves the last, **Most** Significant, limb of the Bigint
	/// @pre The BigInt contains at least one limb.
	/// @warning Calling this function with empty storage is undefined behavior.
	/// @return limb_t value of the last limb
	[[nodiscard]] inline limb_t getLastLimb() const noexcept;

	/// @brief Returns the first, **Least** Significant, limb of the Bigint
	/// @pre The BigInt contains at least one limb.
	/// @warning Calling this function with empty storage is undefined behavior.
	/// @return limb_t value of the first limb
	[[nodiscard]] inline limb_t getFirstLimb() const noexcept;

	/// @brief Inspects the stored sign flag, independently of normalization.
	/// @return True if the sign flag is negative, including non-normalized negative zero.
	[[nodiscard]] inline bool isNegative() const noexcept;

	/// @brief Checks whether a normalized BigInt represents zero.
	/// @pre The BigInt is normalized.
	/// @return True if exactly one zero limb is stored; false otherwise.
	/// @note The underlying check does not inspect the sign flag.
	[[nodiscard]] inline bool isZero() const noexcept;


	/// @brief Converts the BigInt to its exact decimal representation.
	/// @pre The BigInt is normalised.
	/// @return Decimal text without rounding or scientific notation.
	/// @note Zero is represented as "0".
	/// @note The successful result is lossless and accepted by the decimal-string constructor.
	/// Formatting or reconstruction may fail due to resource or capacity limits.
	/// @throws std::logic_error If the BigInt is not normalised.
	/// @throws std::length_error If the digit count or output length exceeds supported capacity.
	/// @throws std::runtime_error If internal limb formatting fails.
	/// @see BigInt::toString()
	[[nodiscard]] std::string toStringDec() const;

	/// @brief Converts the BigInt to scientific notation.
	/// @pre The BigInt is normalised.
	/// @param maxSigDig Maximum number of significant digits; must be positive.
	/// @param pad If true, pads the mantissa to exactly maxSigDig digits.
	/// @return Scientific notation with an explicitly signed exponent.
	/// @note Rounds to nearest, with ties away from zero.
	/// @note Without padding, trailing zeroes are removed only when the original digit count exceeds maxSigDig.
	/// @note For zero, precision one produces "0e+0"; larger precisions produce "0." followed by
	/// maxSigDig - 1 zeroes and "e+0", regardless of pad.
	/// @note Scientific notation is display text, not accepted by the decimal-string parser.
	/// A large precision without padding does not require a correspondingly large mantissa for a nonzero value
	/// whose digit count fits within that precision. Resource failures may propagate.
	/// @throws std::invalid_argument If maxSigDig is zero.
	/// @throws std::logic_error If the BigInt is not normalised.
	/// @throws std::length_error If the digit count or output length exceeds supported capacity.
	/// @throws std::runtime_error If internal limb formatting fails.
	/// @see BigInt::toString()
	[[nodiscard]] std::string toStringSci(const std::size_t maxSigDig = 20, const bool pad = false) const;

	/// @brief Converts the BigInt to its default display representation.
	/// @pre The BigInt is normalised.
	/// @return Exact decimal text for up to 20 digits; compact scientific notation with up to 20 significant digits otherwise.
	/// @note Large values may be rounded for display. Scientific notation is not accepted by the numeric parser.
	/// Use toStringDec() for lossless decimal serialization.
	/// @throws std::logic_error If the BigInt is not normalised.
	/// @throws std::length_error If the digit count or output length exceeds supported capacity.
	/// @throws std::runtime_error If internal limb formatting fails.
	/// @see BigInt::toStringDec()
	/// @see BigInt::toStringSci()
	[[nodiscard]] std::string toString() const;

	/// @brief Sets the stored sign flag without changing the magnitude.
	/// @param neg New negative-sign flag.
	/// @note Does not normalize the representation and may produce non-normalized negative zero.
	inline void setNegative(const bool neg);

	/// @brief Sets a magnitude limb and normalizes the result.
	/// @param index Zero-based limb index, least significant first.
	/// @param value New limb value.
	/// @return True on success; false if the value exceeds STORAGE_MAX, without modifying the object.
	/// @note An out-of-range zero write is a successful no-op, without resizing or normalization.
	/// @note Successful writes preserve the sign unless the resulting magnitude is zero.
	/// @warning Resource failures may leave the representation changed or non-normalized; see the class exception contract.
	/// @throws std::length_error If a valid write requires an unrepresentable storage size.
	/// @see BigInt::setLimbRaw()
	/// @see BigInt::normalise()
	bool setLimb(const std::size_t index, const limb_t value);

	/// @brief Sets a magnitude limb without normalizing the representation.
	/// @param index Zero-based limb index, least significant first.
	/// @param value New limb value.
	/// @return True on success; false if the value exceeds STORAGE_MAX, without modifying the object.
	/// @note Out-of-range writes extend storage with zero-filled limbs, even when value is zero.
	/// @attention The resulting representation may require normalization before numerical operations.
	/// @warning Resource failures may leave the representation changed or non-normalized; see the class exception contract.
	/// @throws std::length_error If a valid write requires an unrepresentable storage size.
	/// @note The stored sign is preserved, even when the resulting magnitude is zero.
	/// @see BigInt::setLimb()
	/// @see BigInt::normalise()
	bool setLimbRaw(const std::size_t index, const limb_t value);

	/// @brief Restores a canonical magnitude and sign representation.
	/// @note Removes redundant most significant zero limbs, replaces empty storage with zero,
	/// and clears the negative sign for zero.
	/// @note Normalization is guaranteed only on successful completion. A resource failure may leave
	/// a valid but non-normalized object, including empty storage.
	void normalise();

	/// @brief Checks whether the stored representation is normalized.
	/// @return True for a nonempty representation without redundant most significant zero limbs,
	/// with a nonnegative sign if the magnitude is zero.
	/// @note Empty storage is not normalized. Does not modify the object.
	[[nodiscard]] inline bool isNormalised() const noexcept;

	/// @brief Converts the BigInt to its Boolean value.
	/// @pre The BigInt is normalised.
	/// @return False if the value is zero; true otherwise.
	/// @note Conversion is explicit and does not modify the BigInt.
	/// @see BigInt::isZero()
	[[nodiscard]] explicit operator bool() const noexcept;

	/// @brief Reverses the sign of the BigInt in place.
	/// @pre The BigInt is normalised.
	/// @return Reference to the modified BigInt.
	/// @note Zero remains nonnegative.
	/// @note The magnitude limbs are unchanged; only the sign flag of a nonzero value is reversed.
	/// @see BigInt::operator-()
	BigInt& negate();

	/// @brief Returns an unchanged copy of the BigInt.
	/// @pre The BigInt is normalised.
	/// @return An independent BigInt with the same value and representation.
	/// @note The original BigInt is not modified.
	[[nodiscard]] BigInt operator+() const;

	/// @brief Returns the arithmetic negation of the BigInt.
	/// @pre The BigInt is normalised.
	/// @return An independent BigInt with its sign reversed.
	/// @note Zero remains nonnegative.
	/// @note The original BigInt and its magnitude are unchanged.
	/// @see BigInt::negate()
	[[nodiscard]] BigInt operator-() const;

	/// @brief Tests numerical equality with another BigInt.
	/// @param b BigInt to compare against.
	/// @pre Both operands are normalized.
	/// @return True if both values are equal.
	/// @note Compares the stored sign and limb sequence directly, without checking normalization.
	[[nodiscard]] bool operator==(const BigInt& b) const;
	/// @brief Compares the numerical value with another BigInt.
	/// @param b BigInt to compare against.
	/// @pre Both operands are normalized.
	/// @return Strong ordering of this value relative to b.
	/// @throws std::logic_error If either operand is not normalized, except for self-comparison.
	[[nodiscard]] std::strong_ordering operator<=>(const BigInt& b) const;

	/// @brief Compares the numerical value with an integral operand.
	/// @tparam T Integral operand type.
	/// @param num Value to compare against.
	/// @pre The BigInt is normalized.
	/// @return Exact strong ordering, without narrowing the BigInt.
	/// @throws std::logic_error If the BigInt is not normalized.
	template <std::integral T>
	[[nodiscard]] std::strong_ordering operator<=>(const T num) const;

	/// @brief Tests exact numerical equality with an integral operand.
	/// @tparam T Integral operand type.
	/// @param num Value to compare against.
	/// @pre The BigInt is normalized.
	/// @return True if the values are equal.
	/// @throws std::logic_error If the BigInt is not normalized.
	template <std::integral T>
	[[nodiscard]] inline bool operator==(const T num) const;

	/// @brief Compares the numerical value with decimal numeric text.
	/// @param str Decimal text to validate and compare against.
	/// @pre The BigInt is normalized.
	/// @return Partial ordering; unordered for malformed, empty or space/tab-only text.
	/// @note Nonzero fractional digits participate in the comparison; no truncation is performed.
	/// @throws std::logic_error If the BigInt is not normalized.
	/// @see bigint::strIsNum()
	[[nodiscard]] std::partial_ordering operator<=>(const std::string_view str) const;

	/// @brief Tests exact numerical equality with decimal numeric text.
	/// @param str Decimal text to validate and compare against.
	/// @pre The BigInt is normalized.
	/// @return True only for valid text representing the same integer value.
	/// @note Malformed or empty text and nonzero fractional magnitudes compare unequal.
	/// @throws std::logic_error If the BigInt is not normalized.
	[[nodiscard]] bool operator==(const std::string_view str) const;

	/// @brief Compares the numerical value with a floating-point operand.
	/// @tparam T Floating-point operand type.
	/// @param num Value to compare against.
	/// @pre The BigInt is normalized.
	/// @return Partial ordering; unordered for NaN.
	/// @note Negative infinity is less than every BigInt; positive infinity is greater.
	/// @note Nonzero fractional magnitudes participate in ordering, and signed zeros compare equivalently.
	/// @throws std::logic_error If the BigInt is not normalized.
	/// @throws std::runtime_error If decimal formatting fails.
	template <std::floating_point T>
	[[nodiscard]] std::partial_ordering operator<=>(const T num) const;

	/// @brief Tests exact numerical equality with a floating-point operand.
	/// @tparam T Floating-point operand type.
	/// @param num Value to compare against.
	/// @pre The BigInt is normalized.
	/// @return True only if num is finite, integer-valued and numerically equal to this BigInt.
	/// @note Both signed zeros compare equal to canonical BigInt zero.
	/// @throws std::logic_error If the BigInt is not normalized.
	/// @throws std::runtime_error If decimal formatting fails.
	template <std::floating_point T>
	[[nodiscard]] bool operator==(const T num) const;

	//alright, time to work on all the magic :3

	/// @brief Multiplies this BigInt by 2 raised to count.
	/// @param count Nonnegative shift count.
	/// @note Built-in integral counts convert implicitly to BigInt; floating-point and direct decimal-text counts
	/// are not supported by any of the four shift operators.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized result.
	/// @throws std::domain_error If count is negative; this BigInt remains unchanged.
	/// @throws std::length_error If the result is determined to exceed storage capacity.
	/// @note Self-aliasing is supported.
	/// @note Zero remains zero for any nonnegative count.
	/// @note Resource failures may leave this BigInt changed or non-normalized.
	BigInt& operator<<=(const BigInt& count);

	/// @brief Calculates the exact product of this BigInt and 2 raised to count.
	/// @param count Nonnegative shift count.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized result; neither operand is modified.
	/// @throws std::domain_error If count is negative.
	/// @throws std::length_error If the result is determined to exceed storage capacity.
	[[nodiscard]] BigInt operator<<(const BigInt& count) const;

	/// @brief Divides this BigInt by 2 raised to count, rounding toward negative infinity.
	/// @param count Nonnegative shift count.
	/// @pre Both operands are normalized.
	/// @return Reference to this BigInt containing the normalized result.
	/// @throws std::domain_error If count is negative; this BigInt remains unchanged.
	/// @note Self-aliasing is supported.
	/// @note Sufficiently large counts produce zero or negative one, depending on the original sign.
	/// @note Resource failures may leave this BigInt changed or non-normalized.	
	BigInt& operator>>=(const BigInt& count);

	/// @brief Calculates floor division of this BigInt by 2 raised to count.
	/// @param count Nonnegative shift count.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized result; neither operand is modified.
	/// @throws std::domain_error If count is negative.
	/// @note Sufficiently large counts produce zero or negative one.
	[[nodiscard]] BigInt operator>>(const BigInt& count) const;

	// "You do not fit in here"

	/// @brief Prohibits floating-point shift counts.
	/// @tparam T Floating-point operand type.
	template <std::floating_point T>
	BigInt& operator<<=(T) = delete;

	/// @brief Prohibits floating-point shift counts.
	/// @tparam T Floating-point operand type.
	template <std::floating_point T>
	BigInt operator<<(T) const = delete;

	/// @brief Prohibits floating-point shift counts.
	/// @tparam T Floating-point operand type.
	template <std::floating_point T>
	BigInt& operator>>=(T) = delete;

	/// @brief Prohibits floating-point shift counts.
	/// @tparam T Floating-point operand type.
	template <std::floating_point T>
	BigInt operator>>(T) const = delete;

	/// @brief Checks whether the mathematical value is even.
	/// @pre The BigInt is normalized.
	/// @return True if the value is divisible by two.
	/// @note Zero is even. The sign does not affect parity.
	/// @see BigInt::isOdd()
	[[nodiscard]] inline bool isEven() const noexcept;

	/// @brief Checks whether the mathematical value is odd.
	/// @pre The BigInt is normalized.
	/// @return True if the value is not divisible by two.
	/// @note The sign does not affect parity.
	/// @see BigInt::isEven()
	[[nodiscard]] inline bool isOdd() const noexcept;

	/// @brief Returns the mathematical sign of the value.
	/// @pre The BigInt is normalized.
	/// @return -1 for negative values, 0 for zero, and 1 for positive values.
	/// @see BigInt::isNegative()
	/// @see BigInt::isZero()
	[[nodiscard]] inline int sign() const noexcept;

	/// @brief Exchanges the stored representations of two BigInt objects.
	/// @param other BigInt with which to exchange storage and sign.
	/// @note Normalization is not required for either object.
	/// @note Exchanges the exact limb sequences and sign flags without
	/// normalization, including empty or non-normalized representations.
	/// @note Performs no magnitude copying and requires constant time.
	/// @note Self-swapping preserves the stored representation.
	inline void swap(BigInt& other) noexcept;

	/// @brief Checks whether the mathematical value is strictly positive.
	/// @pre The BigInt is normalized.
	/// @return True if the value is greater than zero; false otherwise.
	/// @see BigInt::sign()
	[[nodiscard]] inline bool isPositive() const noexcept;

	/// @brief Converts the mathematical value to a native integral type.
	/// @tparam T Destination integral type.
	/// @pre The BigInt is normalized.
	/// @return Optional containing the exact converted value, or std::nullopt
	/// if the value is outside the destination type's representable range.
	/// @note Negative values cannot be converted to unsigned types,
	/// except for bool, which uses the existing Boolean interpretation.
	/// @note Conversion to bool always returns an engaged optional:
	/// false for zero and true for any nonzero value.
	/// @note Does not allocate memory or modify the source representation.
	/// @see BigInt::operator bool()
	template <std::integral T>
	[[nodiscard]] std::optional<T> toInt() const noexcept;

	/// @brief Converts the mathematical value to a native floating-point type.
	/// @tparam T Destination floating-point type.
	/// @pre The BigInt is normalized.
	/// @return Optional containing a finite floating-point representation,
	/// or std::nullopt if the value exceeds the destination's finite range.
	/// @note Values that cannot be represented exactly may be rounded
	/// according to std::from_chars floating-point conversion semantics.
	/// @note Mathematical values outside the finite destination range are
	/// rejected even if rounding could produce a finite result.
	/// @note Returns neither infinity nor NaN. Does not modify the source.
	/// @note Explicit conversion storage is bounded by the destination type's
	/// maximum decimal exponent, independently of the source magnitude.
	/// @throws std::runtime_error If internal decimal formatting or
	/// floating-point conversion fails unexpectedly.
	/// @see BigInt::toFloatExact()
	template <std::floating_point T>
	[[nodiscard]] std::optional<T> toFloat() const;

	/// @brief Converts the mathematical value to a native floating-point
	/// type without loss of numerical precision.
	/// @tparam T Destination floating-point type.
	/// @pre The BigInt is normalized.
	/// @return Optional containing the exact floating-point representation,
	/// or std::nullopt if the value is outside the finite destination range
	/// or cannot be represented exactly.
	/// @note Uses the rounded conversion and verifies numerical equality
	/// against the original BigInt. Does not modify the source.
	/// @throws std::runtime_error If internal decimal formatting or
	/// floating-point conversion fails unexpectedly.
	/// @see BigInt::toFloat()
	template <std::floating_point T>
	[[nodiscard]] inline std::optional<T> toFloatExact() const;

	/// @brief Calculates the integer quotient and remainder simultaneously.
	/// @param rhs Divisor.
	/// @pre Both operands are normalized.
	/// @return Independent, normalized quotient and remainder.
	/// @throws std::domain_error If rhs is zero.
	/// @note The quotient is truncated toward zero.
	/// @note A nonzero remainder has the sign of the dividend.
	/// @note The results satisfy dividend = divisor * quotient + remainder,
	/// with the absolute remainder strictly smaller than the absolute divisor.
	/// @note Both results are obtained using one shared division calculation.
	/// @note Self-division is supported. Neither operand is modified.
	/// @see bigint::DivModResult
	/// @see BigInt::operator/()
	/// @see BigInt::operator%()
	[[nodiscard]] bigint::DivModResult divmod(const BigInt& rhs) const;

private:
	/// @brief Compares two magnitudes independently of their signs.
	/// @param rhs Right-hand operand.
	/// @pre Both operands are normalized.
	/// @return Strong ordering of the magnitude of this BigInt relative to rhs.
	[[nodiscard]] std::strong_ordering compareMagnitude(const BigInt& rhs) const noexcept;

	/// @brief Adds rhs's magnitude to this magnitude without changing the sign.
	/// @param rhs Right-hand operand; may alias this BigInt.
	/// @pre Both operands are normalized.
	/// @note The sum of two limbs and a carry is at most 2 * STORAGE_MASK - 1.
	/// The carry is either zero or one; a final carry may require extending storage.
	/// @note The result is normalized on success. An allocation failure can occur after lower limbs have changed.
	void addMagnitude(const BigInt& rhs);

	/// @brief Replaces this magnitude with the absolute difference of the magnitudes.
	/// @param rhs Right-hand operand.
	/// @param rhsGreater True if rhs's magnitude is strictly greater than this magnitude.
	/// @pre Both operands are normalized and rhsGreater correctly describes their magnitude ordering.
	/// @note Preserves the original sign unless the result is canonical zero.
	/// @note Equal magnitudes require rhsGreater == false. Self-aliasing is supported in that case.
	/// The borrow is either zero or one and must be exhausted at the most significant limb.
	/// Normalization removes redundant high zero limbs and clears the sign of zero.
	void subtractMagnitude(const BigInt& rhs, bool rhsGreater);

	/// @brief Adds or subtracts rhs in place using signed magnitude arithmetic.
	/// @param rhs Right-hand operand; may alias this BigInt.
	/// @param subtract True for subtraction; false for addition.
	/// @pre Both operands are normalized.
	/// @note Subtraction is treated as addition with an inverted effective right-hand sign.
	/// Equal opposing magnitudes cancel to canonical zero; otherwise the larger magnitude determines the sign.
	/// @note The class exception contract applies to partial mutations on failure.
	void addOrSubtract(const BigInt& rhs, bool subtract);

	/// @brief Writes the unsigned product of this magnitude and a single limb into result.
	/// @param multiplier Magnitude limb in [0, STORAGE_MAX].
	/// @param result Independent scratch destination; previous contents are replaced.
	/// @pre This BigInt is normalized and result does not alias this BigInt.
	/// @pre multiplier is in [0, STORAGE_MAX].
	/// @note The result is normalized and nonnegative on success; scratch storage is reused.
	/// The outgoing carry is at most STORAGE_MAX. The source is unchanged; scratch contents
	/// may be partially replaced if allocation fails.
	void multiplyMagnitudeByLimb(limb_t multiplier, BigInt& result) const;

	/// @brief Shifts the magnitude left by a single chunk.
	/// @param bits Shift count in [0, bigint::SHIFT_CHUNK_BITS].
	/// @pre This BigInt is normalized.
	/// @note Preserves the sign and normalization on success.
	void shiftMagnitudeLeft(unsigned int bits);

	/// @brief Shifts the magnitude right by a single chunk.
	/// @param bits Shift count in [0, bigint::SHIFT_CHUNK_BITS].
	/// @pre This BigInt is normalized.
	/// @return True if the discarded remainder is nonzero.
	/// @note Normalizes the result without performing signed floor rounding.
	[[nodiscard]] bool shiftMagnitudeRight(unsigned int bits);

	/// @brief Consumes up to one chunk of an arbitrary-precision shift count.
	/// @param remaining Remaining shift count, modified in place.
	/// @pre remaining is normalized and nonnegative.
	/// @return Number of consumed bits.
	/// @note Preserves normalization and nonnegativity on success.
	/// Consumes min(remaining, bigint::SHIFT_CHUNK_BITS) exactly; a positive count always makes progress.
	/// Only the consumed chunk is converted to a native count.
	[[nodiscard]] static unsigned int consumeShiftChunk(BigInt& remaining);

	/// @brief Validates the mathematical domain of a shift count.
	/// @param count Shift count to validate.
	/// @pre count is normalized.
	/// @throws std::domain_error If count is negative.
	inline static void validateShiftCount(const BigInt& count);

	/// @brief Rejects left shifts that provably exceed container capacity.
	/// @param count Nonnegative shift count.
	/// @pre Both operands are normalized.
	/// @throws std::length_error If the shifted magnitude cannot fit.
	/// @note Uses a conservative integer bound rather than an exact capacity threshold.
	/// @note Passing validation does not guarantee sufficient storage resources.
	inline void validateLeftShiftCapacity(const BigInt& count) const;

	/// @brief Validates the mathematical domain of a divisor.
	/// @param rhs Divisor to validate.
	/// @pre rhs is normalized.
	/// @throws std::domain_error If rhs is zero.
	static void validateDivisor(const BigInt& rhs);

	/// @brief Calculates the requested results using shared integer division.
	/// @param rhs Nonzero divisor.
	/// @param quotient Destination for the quotient, or nullptr if not requested.
	/// @param remainder Destination for the remainder, or nullptr if not requested.
	/// @pre Both operands are normalized.
	/// @pre rhs is nonzero and has been validated.
	/// @pre At least one result destination is provided.
	/// @pre Each provided destination initially contains canonical zero.
	/// @pre Provided destinations are distinct and do not alias either operand.
	/// @note Neither input operand is modified.
	/// @note Successful output values are normalized.
	/// @note The quotient truncates toward zero, and a nonzero remainder
	/// inherits the dividend's sign.
	/// @note Quotient storage is allocated only when requested.
	/// @note The provided remainder destination is reused as working storage.
	/// If no remainder is requested, temporary remainder storage is used.
	void divide(const BigInt& rhs, BigInt* quotient, BigInt* remainder) const;

	/// @brief Replaces the value with a normalized integral value.
	/// @tparam T Integral operand type.
	/// @param num Value to convert exactly.
	template <std::integral T>
	void copyFromInt(const T num);

	/// @brief Replaces the value with the integer part of a floating-point number.
	/// @tparam T Floating-point type supported by std::floating_point.
	/// @param num Floating-point value to convert.
	/// @throws std::domain_error If the value is NaN or infinity.
	/// @throws std::runtime_error If decimal formatting fails.
	/// @note Truncates toward zero, preserving the exact integer part of the received floating-point value.
	/// @note Successful conversion produces a normalized representation.
	template <std::floating_point T>
	void copyFromFloat(const T num);

	/// @brief Validates decimal text and replaces the value with its integer part.
	/// @param str Text to convert.
	/// @throws std::invalid_argument If nonempty text is malformed.
	/// @note Empty or space/tab-only text produces canonical zero; invalid input does not modify the object.
	/// @see bigint::strIsNum()
	void copyFromString(const std::string_view str);

	/// @brief Replaces the value using prevalidated decimal components.
	/// @param result Validated numeric components or an Empty validation result.
	/// @pre The validation status is Valid or Empty. Valid results must contain a canonical nonempty integer digit view.
	/// @note The fractional part is discarded, and the result is normalized.
	/// @note Empty input or a zero integer portion produces canonical zero.
	void copyFromValidString(const bigint::StrValidation& result);

	/// @brief Clears all stored limbs and resets the sign flag.
	/// @param shrink If true, requests release of unused storage.
	/// @note Leaves an empty, non-normalized representation on successful completion.
	inline void clear(const bool shrink = false);

	/// @brief Writes leading decimal magnitude digits without sign or rounding.
	/// @param destination Writable storage for count characters.
	/// @param count Number of leading magnitude digits to write.
	/// @pre This BigInt is normalized; count does not exceed the magnitude's digit count.
	/// @pre destination points to at least count writable characters when count is nonzero.
	/// @note Visits limbs from most to least significant, padding every nonleading limb to LIMB_DIGITS digits.
	/// Stops after count digits, without allocation or a null terminator; count == 0 performs no writes.
	/// @throws std::runtime_error If internal limb formatting fails.
	void writeDecimalDigits(char* destination, std::size_t count) const;

	/// @brief Converts a validated decimal digit group into a magnitude limb.
	/// @param str Decimal digits, possibly with leading zeros.
	/// @pre str contains between one and LIMB_DIGITS decimal digits.
	/// @return Exact limb value.
	/// @note Does not validate digits or check overflow.
	[[nodiscard]] static constexpr limb_t parseDecimalLimb(const std::string_view str) noexcept;

	/// @brief Converts a compile-time fixed-width decimal digit group into an integer.
	/// @tparam K Number of digits; must be between one and LIMB_DIGITS.
	/// @param ptr Pointer to at least K valid decimal digits.
	/// @return Exact unsigned magnitude of the K digits.
	/// @note No syntax or bounds checks are performed.
	template <unsigned K>
	[[nodiscard]] static constexpr limb_t parseFixedDecimalDigits(const char* ptr) noexcept;

	/// @brief Compares this value with prepared decimal numeric components.
	/// @param intPart Canonical integer magnitude digits, without sign or decimal point.
	/// @param negative Numerical sign of the complete operand.
	/// @param hasFraction True if the fractional magnitude is nonzero.
	/// @pre This BigInt is normalized; intPart is nonempty, validated and has no redundant leading zeros.
	/// @pre A zero operand (intPart == "0" and no fraction) must be nonnegative.
	/// @return Exact strong ordering of this value relative to the prepared decimal operand.
	/// @note Does not validate the supplied components or construct a temporary BigInt.
	/// Unlike the public partial-ordering comparisons, this helper receives only validated, ordered values.
	[[nodiscard]] std::strong_ordering compareDecimalString(std::string_view intPart, bool negative, bool hasFraction) const noexcept;

	/// Magnitude limbs stored least significant first.
	/// @see limb_t
	std::deque<limb_t> m_lstDigits;

	/// Stored negative-sign flag, independent of magnitude.
	bool m_bNegative;

	//friendzone :3
	/// @brief Grants test-only inspection of the underlying representation.
	friend bigint_test::Inspector;

	/// @brief Writes the BigInt using its default display representation.
	/// @param os Output stream to write to.
	/// @param value BigInt value to display.
	/// @return Reference to the output stream.
	/// @pre The BigInt is normalised.
	/// @note Uses toString(); numeric formatting manipulators do not customize the BigInt's numeric representation.
	/// @note Ordinary string field width, fill and alignment apply. Use toStringDec() for lossless decimal output.
	/// @note Formatting precedes string insertion. Formatting and stream I/O failures may propagate;
	/// the source representation is unchanged, but the stream may already contain partial output.
	/// @throws std::logic_error If the BigInt is not normalised.
	/// @see BigInt::toString()
	friend inline std::ostream& operator<<(std::ostream& os, const BigInt& value);

	/// @brief Extracts a decimal numeric value from an input stream.
	/// @param is Input stream to read from.
	/// @param value BigInt to receive the extracted value.
	/// @return Reference to the input stream.
	/// @note Reads one locale-delimited token using the decimal-string grammar.
	/// @note Empty and space/tab-only tokens are rejected, unlike direct string assignment.
	/// @note Fractional digits are truncated toward zero.
	/// @note Missing or invalid tokens set failbit without modifying the BigInt.
	/// @note The destination need not be normalized. Successful extraction produces a normalized BigInt.
	/// The token may already have been consumed on failure. Resource and diagnostic failures follow the class exception contract.
	/// @throws std::ios_base::failure If stream failure exceptions are enabled.
	/// @see bigint::strIsNum()
	friend inline std::istream& operator>>(std::istream& is, BigInt& value);
};

/// @brief Exchanges the stored representations of two BigInt objects.
/// @param lhs First BigInt.
/// @param rhs Second BigInt.
/// @note Normalization is not required.
/// @see BigInt::swap()
inline void swap(BigInt& lhs, BigInt& rhs) noexcept {
	lhs.swap(rhs);
}

namespace bigint {
	/// @brief Combined result of signed integer division.
	/// @see BigInt::divmod()
	struct DivModResult {
		/// @brief Integer quotient truncated toward zero.
		BigInt quotient;

		/// @brief Integer remainder, with the dividend's sign when nonzero.
		BigInt remainder;
	};
}

#endif //CSC_481_BIGINT_BIGINT_DECLARATION_HPP
