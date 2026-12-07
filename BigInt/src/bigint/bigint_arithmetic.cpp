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
BigInt &BigInt::operator+=(const BigInt &rhs) {
    BigInt sum = *this + rhs;
    *this = std::move(sum);
    return *this;
}

    BigInt BigInt::operator+(const BigInt &rhs) const {
        BigInt result;
        constexpr limb_t chunkBase = STORAGE_MASK;
        result.m_lstDigits.clear();
        bool rhsGreater = false;
        bool equal = false;

        if (getLimbCount() != rhs.getLimbCount()) {
            rhsGreater = (getLimbCount() < rhs.getLimbCount());
        } else {
            bool foundDifference = false;

            for (std::size_t i = getLimbCount(); i > 0; --i) {
                if (getLimb(i - 1) != rhs.getLimb(i - 1)) {
                    rhsGreater = (getLimb(i - 1) < rhs.getLimb(i - 1));
                    foundDifference = true;
                    break;
                }
            }
            equal = !foundDifference;
        }

        //addition algo

        if (m_bNegative == rhs.m_bNegative) {
            limb_t carryOver = 0;

            for (std::size_t i = 0; i < std::max(getLimbCount(), rhs.getLimbCount()); ++i) {
                const limb_t newSum = getLimb(i) + rhs.getLimb(i) + carryOver;
                result.m_lstDigits.push_back(newSum % chunkBase);
                carryOver = newSum / chunkBase;
            }

            //catch the nonzero
            if (carryOver != 0) {
                result.m_lstDigits.push_back(carryOver);
            }

            //copy lhs sign
            result.m_bNegative = m_bNegative;
        }
        //returns 0 since identical nums but different signs
        else if (equal) {
            result.m_lstDigits.push_back(0);
            result.m_bNegative = false;
        } else {
            const BigInt &larger = rhsGreater ? rhs : *this;
            const BigInt &smaller = rhsGreater ? *this : rhs;
            limb_t borrowOver = 0;
            result.m_bNegative = larger.m_bNegative;

            for (std::size_t i = 0; i < larger.getLimbCount(); ++i) {
                const limb_t smallerLimb = smaller.getLimb(i);
                const limb_t largerLimb = larger.getLimb(i);

                //largerLimb needs SmallerLimb to spot him
                if (largerLimb < smallerLimb + borrowOver) {
                    result.m_lstDigits.push_back(largerLimb + chunkBase - smallerLimb - borrowOver);
                    borrowOver = 1;
                } else {
                    result.m_lstDigits.push_back(largerLimb - smallerLimb - borrowOver);
                    borrowOver = 0;
                }
            }
        }

        result.normalise();
        return result;
    }

//-----------------------Subtraction----------------------------------

//operator+, do this guy's job please

BigInt &BigInt::operator-=(const BigInt &rhs) {
    BigInt sub = *this - (rhs);
    *this = std::move(sub);
    return *this;
}

BigInt BigInt::operator-(const BigInt& rhs) const {
    return *this + (-rhs);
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

    BigInt dividend = *this;
    BigInt divisor = rhs;
    dividend.setNegative(false);
    divisor.setNegative(false);

    const auto compareMag = [](const BigInt& left, const BigInt& right) {
        if (left.getLimbCount() < right.getLimbCount()) {
            return -1;
        }
        if (left.getLimbCount() > right.getLimbCount()) {
            return 1;
        }

        for (std::size_t i = left.getLimbCount(); i > 0; --i) {
            if (left.getLimb(i - 1) < right.getLimb(i - 1)) {
                return -1;
            }
            if (left.getLimb(i - 1) > right.getLimb(i - 1)) {
                return 1;
            }
        }

        return 0;
    };

    const auto subtractMag = [](BigInt& larger, const BigInt& smaller) {
        limb_t borrow = 0;

        for (std::size_t i = 0; i < larger.getLimbCount(); ++i) {
            const limb_t largeLimb = larger.getLimb(i);
            const limb_t smallLimb = smaller.getLimb(i);
            const limb_t minus = smallLimb + borrow;

            if (largeLimb < minus) {
                larger.m_lstDigits[i] =
                    largeLimb + STORAGE_MASK - minus;
                borrow = 1;
            } else {
                larger.m_lstDigits[i] = largeLimb - minus;
                borrow = 0;
            }
        }

        if (borrow != 0) {
            throw std::logic_error("Magnitude subtraction underflow");
        }

        larger.normalise();
    };

    const bool calculateQuotient = requestedResult == DivisionResult::Quotient;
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
        if (compareMag(remainder, divisor) < 0) {
            continue;
        }

        limb_t lowerBound = 0;
        limb_t higherBound = STORAGE_MAX;

        while (lowerBound < higherBound) {
            const limb_t middle = lowerBound + (higherBound - lowerBound) / 2 + 1;
            const BigInt trialProduct = divisor * BigInt(middle);

            if (compareMag(trialProduct, remainder) <= 0) {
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
            subtractMag(remainder, product);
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