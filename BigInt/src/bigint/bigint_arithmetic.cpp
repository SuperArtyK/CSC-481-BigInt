#include "bigint/bigint.hpp"
#include <utility>
#include <stdexcept>


BigInt &BigInt::operator*=(const BigInt &rhs) {
    BigInt product = *this * rhs;
    *this = std::move(product);
    return *this;
}

BigInt BigInt::operator*(const BigInt &rhs) const {
    BigInt result;
    std::size_t leftChunkCount = 2 * getLimbCount();
    std::size_t rightChunkCount = 2 * rhs.getLimbCount();
    std::size_t resultChunksCounter = leftChunkCount + rightChunkCount;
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
        limb_t leftLimb = getLimb(i);
        //call me moses the way i split these BigInts
        limb_t a_low = leftLimb % chunkBase;
        limb_t a_high = leftLimb / chunkBase;
        for (std::size_t j = 0; j < rhs.getLimbCount(); j++) {
            limb_t rightLimb = rhs.getLimb(j);
            limb_t b_low = rightLimb % chunkBase;
            limb_t b_high = rightLimb / chunkBase;

            limb_t front = a_low * b_low;
            limb_t middle = (a_low * b_high) + (a_high * b_low);
            limb_t end = a_high * b_high;

            std::size_t baseOffset = 2 * (i + j);
            std::size_t frontIndex = baseOffset;
            std::size_t middleIndex = baseOffset + 1;
            std::size_t endIndex = baseOffset + 2;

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
