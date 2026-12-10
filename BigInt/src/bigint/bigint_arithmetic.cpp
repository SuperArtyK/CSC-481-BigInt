/// @file
/// @brief BigInt binary arithmetic, compound assignment, signed division and bit shifts.

#include "bigint/bigint.hpp"
#include "bigint/limb_arithmetic.hpp"
#include <utility>
#include <stdexcept>
#include <algorithm>
#include <limits>
#include <vector>
#include <bit>
#include <optional>

// Addition, borrow handling and half-limb multiplication must fit in limb_t.
static_assert(STORAGE_MAX <= ( std::numeric_limits<limb_t>::max() - 1 ) / 2,
              "Arithmetic requires room for two limbs and a carry");


//-----------------------------Addition----------------------------------
void BigInt::addMagnitude(const BigInt& rhs) {
	const std::size_t rhsCount = rhs.getLimbCount();
	if (rhsCount > getLimbCount()) {
		m_lstDigits.resize(rhsCount, 0);
	}

	limb_t carry = 0;
	for (std::size_t i = 0; i < rhsCount; ++i) {
		// Read both operands before writing, including when rhs aliases this.
		const limb_t sum = m_lstDigits[i] + rhs.m_lstDigits[i] + carry;
		carry = ( sum >= STORAGE_MASK ) ? 1 : 0;
		m_lstDigits[i] = sum - carry * STORAGE_MASK;
	}

	// Higher limbs need no work once the carry is exhausted.
	for (std::size_t i = rhsCount; carry != 0 && i < getLimbCount(); ++i) {
		const limb_t sum = m_lstDigits[i] + carry;
		carry = ( sum >= STORAGE_MASK ) ? 1 : 0;
		m_lstDigits[i] = sum - carry * STORAGE_MASK;
	}
	if (carry != 0) {
		m_lstDigits.push_back(carry);
	}
}

void BigInt::subtractMagnitude(const BigInt& rhs, const bool rhsGreater) {
	const std::size_t rhsCount = rhs.getLimbCount();
	if (rhsGreater && rhsCount > getLimbCount()) {
		m_lstDigits.resize(rhsCount, 0);
	}

	const std::size_t count = getLimbCount();
	limb_t borrow = 0;
	// When this has the larger magnitude, untouched high limbs need no work
	// after the right operand and the borrow have both been exhausted.
	for (std::size_t i = 0; i < count && ( i < rhsCount || borrow != 0 ); ++i) {
		const limb_t left = m_lstDigits[i];
		const limb_t right = rhs.getLimb(i);
		const limb_t larger = rhsGreater ? right : left;
		const limb_t smaller = rhsGreater ? left : right;
		const limb_t subtrahend = smaller + borrow;
		borrow = ( larger < subtrahend ) ? 1 : 0;
		m_lstDigits[i] = larger + borrow * STORAGE_MASK - subtrahend;
	}
	if (borrow != 0) {
		throw std::logic_error("Magnitude subtraction underflow");
	}
	normalise();
}

void BigInt::addOrSubtract(const BigInt& rhs, const bool subtract) {
	if (rhs.isZero()) {
		return;
	}

	// Treat subtraction as addition with the effective right-hand sign flipped.
	const bool rhsNegative = rhs.m_bNegative != subtract;
	if (m_bNegative == rhsNegative) {
		addMagnitude(rhs);
		return;
	}

	const auto order = compareMagnitude(rhs);
	if (order == 0) {
		m_lstDigits.resize(1);
		m_lstDigits.front() = 0;
		m_bNegative = false;
		return;
	}

	const bool rhsGreater = order < 0;
	subtractMagnitude(rhs, rhsGreater);
	if (rhsGreater) {
		m_bNegative = rhsNegative;
	}
}

BigInt& BigInt::operator+=(const BigInt& rhs) {
	addOrSubtract(rhs, false);
	return *this;
}

BigInt BigInt::operator+(const BigInt& rhs) const {
	BigInt result = *this;
	result += rhs;
	return result;
}

//-----------------------Subtraction----------------------------------
BigInt& BigInt::operator-=(const BigInt& rhs) {
	addOrSubtract(rhs, true);
	return *this;
}

BigInt BigInt::operator-(const BigInt& rhs) const {
	BigInt result = *this;
	result -= rhs;
	return result;
}

//--------------------------Multiplication-------------------------------
static_assert(STORAGE_MAX <= std::numeric_limits<limb_t>::max() / 3,
              "Multiplication requires room for three limbs");

void BigInt::multiplyMagnitudeByLimb(const limb_t multiplier, BigInt& result) const {
	if (multiplier == 0 || isZero()) {
		result.m_lstDigits.resize(1);
		result.m_lstDigits.front() = 0;
		result.m_bNegative = false;
		return;
	}

	const std::size_t count = getLimbCount();
	result.m_lstDigits.resize(count);
	limb_t carry = 0;
	for (std::size_t i = 0; i < count; ++i) {
		const bigint::LimbProduct partial = bigint::multiplyLimbs(m_lstDigits[i], multiplier);
		const limb_t sum = partial.low + carry;
		result.m_lstDigits[i] = sum % STORAGE_MASK;
		carry = partial.high + sum / STORAGE_MASK;
	}
	if (carry != 0) {
		result.m_lstDigits.push_back(carry);
	}
	result.m_bNegative = false;
}

BigInt& BigInt::operator*=(const BigInt& rhs) {
	if (isZero()) {
		return *this;
	}
	if (rhs.isZero()) {
		m_lstDigits.resize(1);
		m_lstDigits.front() = 0;
		m_bNegative = false;
		return *this;
	}
	if (rhs.getLimbCount() == 1 && rhs.getFirstLimb() == 1) {
		m_bNegative = m_bNegative != rhs.m_bNegative;
		return *this;
	}

	BigInt product = *this * rhs;
	*this = std::move(product);
	return *this;
}

BigInt BigInt::operator*(const BigInt& rhs) const {
	if (isZero() || rhs.isZero()) {
		return BigInt();
	}

	const std::size_t leftLimbCount = getLimbCount();
	const std::size_t rightLimbCount = rhs.getLimbCount();
	const bool negative = m_bNegative != rhs.m_bNegative;
	if (leftLimbCount == 1 && getFirstLimb() == 1) {
		BigInt result = rhs;
		result.m_bNegative = negative;
		return result;
	}
	if (rightLimbCount == 1 && rhs.getFirstLimb() == 1) {
		BigInt result = *this;
		result.m_bNegative = negative;
		return result;
	}

	BigInt result;
	if (rightLimbCount == 1) {
		multiplyMagnitudeByLimb(rhs.getFirstLimb(), result);
		result.m_bNegative = negative;
		return result;
	}
	if (leftLimbCount == 1) {
		rhs.multiplyMagnitudeByLimb(getFirstLimb(), result);
		result.m_bNegative = negative;
		return result;
	}

	std::vector<limb_t> product;
	const std::size_t maxCombinedLimbCount =
		std::min(product.max_size(), result.m_lstDigits.max_size());
	if (leftLimbCount > maxCombinedLimbCount || rightLimbCount > maxCombinedLimbCount - leftLimbCount) {
		throw std::length_error("Product exceeds result limb storage");
	}
	product.resize(leftLimbCount + rightLimbCount, 0);

	// Accumulate a full radix-B row at a time, retaining a single carry.
	for (std::size_t i = 0; i < leftLimbCount; ++i) {
		const limb_t left = m_lstDigits[i];
		limb_t carry = 0;
		for (std::size_t j = 0; j < rightLimbCount; ++j) {
			const bigint::LimbProduct partial = bigint::multiplyLimbs(left, rhs.m_lstDigits[j]);
			const limb_t sum = partial.low + product[i + j] + carry;
			product[i + j] = sum % STORAGE_MASK;
			carry = partial.high + sum / STORAGE_MASK;
		}
		// Earlier rows never reach this position.
		product[i + rightLimbCount] = carry;
	}

	// Nonzero normalized operands require either n+m or n+m-1 limbs.
	if (product.back() == 0) {
		product.pop_back();
	}
	result.m_lstDigits.assign(product.begin(), product.end());
	result.m_bNegative = negative;
	return result;
}
//--------------------------Factorial----------------------------------
BigInt BigInt::factorial() const
{
	if (isNegative()) {
		throw std::domain_error(
			"UNDEFINED"
		);
	}
	if (*this > std::numeric_limits<std::uint64_t>::max()) {
		throw std::length_error(
			"Factorial overflow, bigint too big"
		);
	}

	BigInt result = 1;
	//BigInt current = *this;
	std::uint64_t current = toInt<std::uint64_t>().value();
	//while (!current.isZero()) {
	while (current) {
		result = result * current;
		--current;
	}
	return result;
}
//------------------------Division------------------------------------

void BigInt::validateDivisor(const BigInt& rhs) {
	if (rhs.isZero()) {
		throw std::domain_error("Cannot divide by zero");
	}
}


void BigInt::divide(const BigInt& rhs, BigInt* quotient, BigInt* remainder) const {
	// The caller supplies normalized operands, a nonzero
	// divisor, and independent, zero-initialized destinations.

	if (this->isZero()) {
		return;
	}

	// Division by a unit magnitude.
	if (rhs.getLimbCount() == 1 && rhs.getFirstLimb() == 1) {
		if (quotient != nullptr) {
			*quotient = *this;
			quotient->m_bNegative =
				m_bNegative != rhs.m_bNegative;
		}

		return;
	}

	const auto magnitudeOrder = this->compareMagnitude(rhs);

	// Dividend magnitude is smaller than divisor magnitude.
	if (magnitudeOrder < 0) {
		if (remainder != nullptr) {
			*remainder = *this;
		}

		return;
	}

	// Equal magnitudes produce a quotient of +1 or -1
	// and a remainder of zero.
	if (magnitudeOrder == 0) {
		if (quotient != nullptr) {
			*quotient =
				( m_bNegative != rhs.m_bNegative ) ? -1 : 1;
		}

		return;
	}

	// Allocate quotient storage only when requested.
	if (quotient != nullptr) {
		quotient->m_lstDigits.assign(getLimbCount(), 0);
	}

	// Reuse the remainder destination when available.
	// Otherwise construct an internal scratch remainder.
	std::optional<BigInt> scratchRemainder;

	BigInt& partialRemainder =
		remainder != nullptr
			? *remainder
			: scratchRemainder.emplace();

	BigInt trialProduct;

	for (std::size_t i = getLimbCount(); i > 0; --i) {
		// Multiply the partial remainder by the storage radix
		// and append the next dividend limb.
		const limb_t nextLimb = getLimb(i - 1);

		if (partialRemainder.isZero()) {
			partialRemainder.m_lstDigits.front() = nextLimb;
		}
		else {
			partialRemainder.m_lstDigits.push_front(nextLimb);
		}

		// A smaller partial remainder gives a zero quotient limb.
		if (partialRemainder.compareMagnitude(rhs) < 0) {
			continue;
		}

		limb_t lowerBound = 0;
		limb_t higherBound = STORAGE_MAX;

		while (lowerBound < higherBound) {
			const limb_t middle =
				lowerBound + ( higherBound - lowerBound ) / 2 + 1;

			rhs.multiplyMagnitudeByLimb(middle, trialProduct);

			if (trialProduct.compareMagnitude(partialRemainder) <= 0) {
				lowerBound = middle;
			}
			else {
				higherBound = middle - 1;
			}
		}

		if (quotient != nullptr) {
			quotient->m_lstDigits[i - 1] = lowerBound;
		}

		if (lowerBound != 0) {
			rhs.multiplyMagnitudeByLimb(lowerBound, trialProduct);

			partialRemainder.subtractMagnitude(
				trialProduct,
				false
			);
		}
	}

	// Apply the quotient sign and remove redundant leading limbs.
	if (quotient != nullptr) {
		quotient->m_bNegative =
			m_bNegative != rhs.m_bNegative;

		quotient->normalise();
	}

	// A nonzero remainder inherits the dividend's sign.
	if (remainder != nullptr) {
		remainder->m_bNegative =
			m_bNegative && !remainder->isZero();
	}
}


BigInt BigInt::operator/(const BigInt& rhs) const {
	BigInt::validateDivisor(rhs);

	BigInt quotient;

	this->divide(rhs, &quotient, nullptr);

	return quotient;
}

BigInt& BigInt::operator/=(const BigInt& rhs) {
	BigInt quotient = *this / rhs;
	*this = std::move(quotient);
	return *this;
}

bigint::DivModResult BigInt::divmod(const BigInt& rhs) const {
	BigInt::validateDivisor(rhs);

	bigint::DivModResult result;

	this->divide(rhs, &result.quotient, &result.remainder);

	return result;
}

//---------------------------MOD--------------------------------------


BigInt BigInt::operator%(const BigInt& rhs) const {
	BigInt::validateDivisor(rhs);
	
	if (rhs == 1) {
		return 0;
	}
	if (rhs == 2) {
		return this->isOdd();
	}
	
	BigInt remainder;

	this->divide(rhs, nullptr, &remainder);

	return remainder;
}

BigInt& BigInt::operator%=(const BigInt& rhs) {
	BigInt remainder = *this % rhs;
	*this = std::move(remainder);
	return *this;
}


//---------------------------Shifts-----------------------------------

void BigInt::shiftMagnitudeLeft(const unsigned int bits) {
	limb_t carry = 0;

	for (limb_t& limb : m_lstDigits) {
		const auto result =
			bigint::shiftLimbLeft(limb, bits, carry);

		limb = result.limb;
		carry = result.carry;
	}

	if (carry != 0) {
		m_lstDigits.push_back(carry);
	}
}

bool BigInt::shiftMagnitudeRight(const unsigned int bits) {
	limb_t carry = 0;

	for (auto it = m_lstDigits.rbegin();
	     it != m_lstDigits.rend(); ++it) {
		const auto result =
			bigint::shiftLimbRight(*it, bits, carry);

		*it = result.limb;
		carry = result.carry;
	}

	this->normalise();

	return carry != 0;
}

// quick and easy!
unsigned int BigInt::consumeShiftChunk(BigInt& remaining) {
	constexpr unsigned int maxBits = bigint::SHIFT_CHUNK_BITS;

	limb_t& low = remaining.m_lstDigits.front();

	if (low >= maxBits) {
		low -= maxBits;
		return maxBits;
	}

	if (remaining.getLimbCount() == 1) {
		const auto bits = static_cast<unsigned int>(low);
		low = 0;
		return bits;
	}

	remaining -= maxBits;

	return maxBits;
}

BigInt& BigInt::operator<<=(const BigInt& count) {
	BigInt::validateShiftCount(count);

	if (this->isZero() || count.isZero()) {
		return *this;
	}

	// slap the user just in case
	this->validateLeftShiftCapacity(count);

	//if it works, don't fix it
	BigInt remaining = count;

	while (!remaining.isZero()) {
		const unsigned int bits = BigInt::consumeShiftChunk(remaining);

		this->shiftMagnitudeLeft(bits);
	}

	return *this;
}

BigInt BigInt::operator<<(const BigInt& count) const {
	BigInt::validateShiftCount(count);

	BigInt result = *this;
	// eh, this will double-check I know. But it will be after the costly allocation!
	result <<= count;

	return result;
}

BigInt& BigInt::operator>>=(const BigInt& count) {
	BigInt::validateShiftCount(count);

	if (this->isZero() || count.isZero()) {
		return *this;
	}

	// Save the original sign: truncating the magnitude can produce canonical zero.
	const bool negative = this->isNegative();

	// If B = STORAGE_MASK and w = bit_width(B - 1), an L-limb magnitude is
	// strictly less than 2^((L - 1) * w + bit_width(the leading limb)).
	// At or beyond that count, floor division is zero for positive values and -1
	// for negative values. The threshold is independent of the smaller shift chunk width.
	constexpr auto limbBitWidth = std::bit_width(STORAGE_MAX);

	BigInt saturationThreshold = this->getLimbCount() - 1;

	saturationThreshold *= limbBitWidth;
	saturationThreshold += std::bit_width(getLastLimb());

	if (count >= saturationThreshold) {
		// just return -1 or 0 at this point, lol
		this->copyFromInt(( negative ) ? -1 : 0);
		return *this;
	}

	BigInt remaining = count;
	bool discardedNonzero = false;

	while (!remaining.isZero()) {
		const unsigned int bits = BigInt::consumeShiftChunk(remaining);

		// Retain a sticky remainder flag across all chunks, not just the final chunk.
		discardedNonzero |= shiftMagnitudeRight(bits);

		if (this->isZero()) {
			break;
		}
	}

	// Magnitude truncation rounds toward zero; subtract one exactly once to obtain floor division.
	if (negative && discardedNonzero) {
		--( *this );
	}

	return *this;
}

// nice and easy here
BigInt BigInt::operator>>(const BigInt& count) const {
	BigInt::validateShiftCount(count);

	BigInt result = *this;
	result >>= count;

	return result;
}
