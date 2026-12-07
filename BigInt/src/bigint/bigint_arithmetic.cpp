/// @file
/// @brief BigInt binary arithmetic and compound arithmetic assignment.

#include "bigint/bigint.hpp"
#include <utility>
#include <stdexcept>
#include <algorithm>
#include <limits>

// Addition, borrow handling and half-limb multiplication must fit in limb_t.
static_assert(STORAGE_MAX <= (std::numeric_limits<limb_t>::max() - 1) / 2,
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
        carry = (sum >= STORAGE_MASK) ? 1 : 0;
        m_lstDigits[i] = sum - carry * STORAGE_MASK;
    }

    // Higher limbs need no work once the carry is exhausted.
    for (std::size_t i = rhsCount; carry != 0 && i < getLimbCount(); ++i) {
        const limb_t sum = m_lstDigits[i] + carry;
        carry = (sum >= STORAGE_MASK) ? 1 : 0;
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
    for (std::size_t i = 0; i < count && (i < rhsCount || borrow != 0); ++i) {
        const limb_t left = m_lstDigits[i];
        const limb_t right = rhs.getLimb(i);
        const limb_t larger = rhsGreater ? right : left;
        const limb_t smaller = rhsGreater ? left : right;
        const limb_t subtrahend = smaller + borrow;
        borrow = (larger < subtrahend) ? 1 : 0;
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
BigInt &BigInt::operator*=(const BigInt &rhs) {
    BigInt product = *this * rhs;
    *this = std::move(product);
    return *this;
}

BigInt BigInt::operator*(const BigInt &rhs) const {
    BigInt result;
    const std::size_t leftLimbCount = getLimbCount();
    const std::size_t rightLimbCount = rhs.getLimbCount();
    // The chunk buffer uses the same container type as the limb storage.
    const std::size_t maxCombinedLimbCount = result.m_lstDigits.max_size() / 2;
    if (leftLimbCount > maxCombinedLimbCount || rightLimbCount > maxCombinedLimbCount - leftLimbCount) {
        throw std::length_error("Product exceeds result chunk storage");
    }

    const std::size_t resultChunksCounter = 2 * (leftLimbCount + rightLimbCount);
    std::deque<limb_t> resultChunks(resultChunksCounter, 0);
    static_assert(LIMB_DIGITS % 2 == 0,
                  "Multiplication requires an even number of decimal digits per limb");
    constexpr limb_t chunkBase = powersOf10[LIMB_DIGITS / 2];
    const auto addAt = [&resultChunks](std::size_t index, limb_t value) {
        //safety check
        while (value != 0) {
            if (index >= resultChunks.size()) {
                throw std::length_error("Product exceeds result chunk storage");
            }

            const limb_t total = resultChunks[index] + value;
            resultChunks[index] = total % chunkBase;
            value = total / chunkBase;
            ++index;
        }
    };

    for (std::size_t i = 0; i < getLimbCount(); i++) {
        const limb_t leftLimb = getLimb(i);
        //call me moses the way i split these BigInts
        const limb_t a_low = leftLimb % chunkBase;
        const limb_t a_high = leftLimb / chunkBase;
        for (std::size_t j = 0; j < rhs.getLimbCount(); j++) {
            const limb_t rightLimb = rhs.getLimb(j);
            const limb_t b_low = rightLimb % chunkBase;
            const limb_t b_high = rightLimb / chunkBase;

            const limb_t front = a_low * b_low;
            const limb_t middle = (a_low * b_high) + (a_high * b_low);
            const limb_t end = a_high * b_high;

            const std::size_t baseOffset = 2 * (i + j);
            const std::size_t frontIndex = baseOffset;
            const std::size_t middleIndex = baseOffset + 1;
            const std::size_t endIndex = baseOffset + 2;

            addAt(frontIndex, front);
            addAt(middleIndex, middle);
            addAt(endIndex, end);
        }
    }

    result.m_lstDigits.clear();

    for (std::size_t i = 0; i < resultChunks.size(); i += 2) {
        const limb_t low = resultChunks[i];
        const limb_t high = (i + 1 < resultChunks.size()) ? resultChunks[i + 1] : 0;
        result.m_lstDigits.push_back(low + high * chunkBase);
    }

    //negative flag check
    result.m_bNegative = (m_bNegative != rhs.m_bNegative);
    result.normalise();
    return result;
}
//------------------------Division------------------------------------


BigInt BigInt::divide(const BigInt& rhs, const DivisionResult requestedResult) const {
    if (rhs.isZero()) {
        throw std::domain_error("Cannot divide by zero");
    }

    const bool calculateQuotient = requestedResult == DivisionResult::Quotient;
    if (isZero()) {
        return BigInt();
    }

    // Division by a unit magnitude never requires long division.
    if (rhs.getLimbCount() == 1 && rhs.getFirstLimb() == 1) {
        if (!calculateQuotient) {
            return BigInt();
        }
        BigInt result = *this;
        result.m_bNegative = m_bNegative != rhs.m_bNegative;
        return result;
    }

    const auto magnitudeOrder = compareMagnitude(rhs);
    if (magnitudeOrder < 0) {
        if (calculateQuotient) {
            return BigInt();
        }
        return *this;
    }
    if (magnitudeOrder == 0) {
        if (!calculateQuotient) {
            return BigInt();
        }
        return BigInt(m_bNegative != rhs.m_bNegative ? -1 : 1);
    }

    BigInt dividend = *this;
    BigInt divisor = rhs;
    dividend.setNegative(false);
    divisor.setNegative(false);

    BigInt result;
    if (calculateQuotient) {
        result.m_lstDigits.assign(dividend.getLimbCount(), 0);
    }

    BigInt remainder;

    for (std::size_t i = dividend.getLimbCount(); i > 0; --i) {
        // Multiply the remainder by the storage radix and append the next limb.
        const limb_t nextLimb = dividend.getLimb(i - 1);
        if (remainder.isZero()) {
            remainder.m_lstDigits.front() = nextLimb;
        } else {
            remainder.m_lstDigits.push_front(nextLimb);
        }

        // A smaller partial remainder gives a zero quotient limb.
        // If requested, the quotient storage is already initialized to zero.
        if (remainder.compareMagnitude(divisor) < 0) {
            continue;
        }

        limb_t lowerBound = 0;
        limb_t higherBound = STORAGE_MAX;

        while (lowerBound < higherBound) {
            const limb_t middle = lowerBound + (higherBound - lowerBound) / 2 + 1;
            const BigInt trialProduct = divisor * BigInt(middle);

            if (trialProduct.compareMagnitude(remainder) <= 0) {
                lowerBound = middle;
            } else {
                higherBound = middle - 1;
            }
        }

        if (calculateQuotient) {
            result.m_lstDigits[i - 1] = lowerBound;
        }

        if (lowerBound != 0) {
            const BigInt product = divisor * BigInt(lowerBound);
            remainder.subtractMagnitude(product, false);
        }
    }

    if (!calculateQuotient) {
        // The magnitude is already normalized; preserve canonical zero.
        remainder.m_bNegative = m_bNegative && !remainder.isZero();
        return remainder;
    }

    result.m_bNegative = (m_bNegative != rhs.m_bNegative);
    result.normalise();
    return result;
}

BigInt BigInt::operator/(const BigInt& rhs) const {
    return divide(rhs, DivisionResult::Quotient);
}

BigInt& BigInt::operator/=(const BigInt& rhs) {
    BigInt quotient = *this / rhs;
    *this = std::move(quotient);
    return *this;
}
//---------------------------MOD--------------------------------------

BigInt BigInt::operator%(const BigInt& rhs) const {
    return divide(rhs, DivisionResult::Remainder);
}

BigInt& BigInt::operator%=(const BigInt& rhs) {
    BigInt remainder = *this % rhs;
    *this = std::move(remainder);
    return *this;
}