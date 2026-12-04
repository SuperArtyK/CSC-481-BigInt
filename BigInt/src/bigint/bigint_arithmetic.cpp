#include "bigint/bigint.hpp"
#include <utility>
#include <stdexcept>
#include <algorithm>

//-----------------------------Addition----------------------------------
BigInt &BigInt::operator+=(const BigInt &rhs) {
    BigInt sum = *this + rhs;
    *this = std::move(sum);
    return *this;
}

    BigInt BigInt::operator+(const BigInt &rhs) const {
        BigInt result;
        constexpr limb_t chunkBase = 1000000000000000000;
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
                    result.m_lstDigits.push_back(largerLimb - borrowOver);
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


//--------------------------Multiplication-------------------------------
BigInt &BigInt::operator*=(const BigInt &rhs) {
    BigInt product = *this * rhs;
    *this = std::move(product);
    return *this;
}

BigInt BigInt::operator*(const BigInt &rhs) const {
    BigInt result;
    const std::size_t leftChunkCount = 2 * getLimbCount();
    const std::size_t rightChunkCount = 2 * rhs.getLimbCount();
    const std::size_t resultChunksCounter = leftChunkCount + rightChunkCount;
    //Storage for result chunks
    std::deque<limb_t> resultChunks(resultChunksCounter, 0);
    constexpr limb_t chunkBase = 1000000000;
    const auto addAt = [&resultChunks, chunkBase](std::size_t index, limb_t value) {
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