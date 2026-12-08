#include <gtest/gtest.h>
#include <array>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

namespace {
    using bigint_test::Inspector;
    using bigint_test::expectRepresentation;

    // Use literal radix boundaries and reproducible multi-limb cases. No
    // random_device, native overflow, or platform-specific wider integers.
    std::vector<BigInt> operands() {
        std::vector<BigInt> values;
        for (const char* text : {
            "0", "1", "-1", "2", "-3", "999999999999999999",
            "1000000000000000000", "1000000000000000001",
            "-1000000000000000001", "9007199254740993",
            "-18446744073709551615",
            "1000000000000000000000000000000000001",
            "-999999999999999999999999999999999999999999999999999999"
        }) {
            values.emplace_back(std::string_view(text));
        }
        std::mt19937_64 random(0x481);
        for (std::size_t i = 0; i < 6; ++i) {
            BigInt value(0);
            for (std::size_t limb = 0; limb <= i; ++limb) {
                const limb_t digit = static_cast<limb_t>(random() % STORAGE_MASK);
                const bool written = value.setLimbRaw(limb, digit);
                EXPECT_TRUE(written);
            }
            value.setNegative(i % 2 != 0);
            value.normalise();
            values.push_back(std::move(value));
        }
        return values;
    }

    void expectSameValue(const BigInt& actual, const BigInt& expected) {
        ASSERT_TRUE(actual.isNormalised());
        ASSERT_TRUE(expected.isNormalised());
        EXPECT_EQ(actual, expected);
        expectRepresentation(actual, Inspector::getLimbs(expected), expected.isNegative());
    }

    void expectRoundTrip(const BigInt& value) {
        ASSERT_TRUE(value.isNormalised());
        const auto decimal = value.toStringDec();
        const BigInt reconstructed(decimal);
        expectSameValue(reconstructed, value);
        const std::size_t digits = decimal.size() - (value.isNegative() ? 1u : 0u);
        EXPECT_EQ(value.getDigitCount(), digits);
        const BigInt exactCount = value.getDigitCountExact();
        ASSERT_TRUE(exactCount.isNormalised());
        EXPECT_EQ(exactCount, digits);
    }

    template <typename T>
    void expectIntegralRoundTrip(const BigInt& value) {
        const auto converted = value.toInt<T>();
        if (converted) {
            expectSameValue(BigInt(*converted), value);
        }
    }

    template <typename T>
    void expectFloatingRoundTrip(const BigInt& value) {
        const auto rounded = value.toFloat<T>();
        const auto exact = value.toFloatExact<T>();
        if (rounded) {
            EXPECT_EQ(exact.has_value(), value == *rounded);
        } else {
            EXPECT_FALSE(exact.has_value());
        }
        if (exact) {
            expectSameValue(BigInt(*exact), value);
        }
    }
}

TEST(BigintCrossOperator, ArithmeticIdentitiesAndCanonicalResults) {
    const auto values = operands();
    for (std::size_t i = 0; i < values.size(); ++i) {
        const BigInt& a = values[i];
        ASSERT_TRUE(a.isNormalised());
        const auto original = Inspector::getLimbs(a);
        const bool negative = a.isNegative();
        SCOPED_TRACE(a.toStringDec());
        const BigInt negated = -a;
        ASSERT_TRUE(negated.isNormalised());
        expectSameValue(a + negated, BigInt(0));
        expectSameValue(-negated, a);
        BigInt stepped(a);
        ++stepped;
        ASSERT_TRUE(stepped.isNormalised());
        --stepped;
        ASSERT_NO_FATAL_FAILURE(expectSameValue(stepped, a));
        const BigInt before = stepped--;
        expectSameValue(before, a);
        ASSERT_TRUE(stepped.isNormalised());
        ++stepped;
        expectSameValue(stepped, a);

        for (std::size_t j = 0; j < values.size(); ++j) {
            const BigInt& b = values[j];
            const BigInt& c = values[(i + j + 1) % values.size()];
            ASSERT_TRUE(b.isNormalised());
            ASSERT_TRUE(c.isNormalised());
            const auto bLimbs = Inspector::getLimbs(b);
            const auto cLimbs = Inspector::getLimbs(c);
            const bool bNegative = b.isNegative();
            const bool cNegative = c.isNegative();
            SCOPED_TRACE(b.toStringDec());
            const BigInt sum = a + b;
            const BigInt difference = a - b;
            const BigInt product = a * b;
            ASSERT_TRUE(sum.isNormalised());
            ASSERT_TRUE(difference.isNormalised());
            ASSERT_TRUE(product.isNormalised());
            EXPECT_EQ(a == b, difference.isZero());
            EXPECT_EQ(a < b, difference.sign() < 0);
            EXPECT_EQ(a > b, difference.sign() > 0);
            expectSameValue(sum - b, a);
            expectSameValue(difference + b, a);
            expectSameValue(b + a, sum);
            expectSameValue(b * a, product);

            const BigInt inner = b + c;
            const BigInt ac = a * c;
            ASSERT_TRUE(inner.isNormalised());
            ASSERT_TRUE(ac.isNormalised());
            expectSameValue(a * inner, product + ac);
            expectRoundTrip(sum);
            expectRoundTrip(difference);
            expectRoundTrip(product);
            expectRepresentation(b, bLimbs, bNegative);
            expectRepresentation(c, cLimbs, cNegative);
        }
        expectRepresentation(a, original, negative);
    }
}

TEST(BigintCrossOperator, PredicatesAndNativeConversionsAgreeWithArithmetic) {
    for (const BigInt& value : operands()) {
        ASSERT_TRUE(value.isNormalised());
        SCOPED_TRACE(value.toStringDec());
        const auto original = Inspector::getLimbs(value);
        const bool negative = value.isNegative();
        const BigInt parity = value % 2;
        ASSERT_TRUE(parity.isNormalised());
        EXPECT_EQ(value.isEven(), parity == 0);
        EXPECT_EQ(value.isOdd(), parity != 0);
        EXPECT_EQ(value.isZero(), value == 0);
        EXPECT_EQ(value.isPositive(), value > 0);
        EXPECT_EQ(value.isNegative(), value < 0);
        EXPECT_EQ(value.sign(), (value > 0) - (value < 0));
        EXPECT_EQ(static_cast<bool>(value), value != 0);
        const auto boolean = value.toInt<bool>();
        ASSERT_TRUE(boolean.has_value());
        EXPECT_EQ(*boolean, value != 0);
        expectIntegralRoundTrip<signed char>(value);
        expectIntegralRoundTrip<unsigned char>(value);
        expectIntegralRoundTrip<short>(value);
        expectIntegralRoundTrip<unsigned short>(value);
        expectIntegralRoundTrip<int>(value);
        expectIntegralRoundTrip<unsigned int>(value);
        expectIntegralRoundTrip<long>(value);
        expectIntegralRoundTrip<unsigned long>(value);
        expectIntegralRoundTrip<long long>(value);
        expectIntegralRoundTrip<unsigned long long>(value);
        expectFloatingRoundTrip<float>(value);
        expectFloatingRoundTrip<double>(value);
        expectFloatingRoundTrip<long double>(value);
        expectRoundTrip(value);
        expectRepresentation(value, original, negative);
    }
}

TEST(BigintCrossOperator, ShiftsAgreeWithMultiplicationAndFloorDivision) {
    // Construct powers of two by multiplication, not by the shift under test.
    constexpr std::array counts{0, 1, 17, 18, 19, 35, 36, 37, 59, 60, 61, 127, 128};
    const auto values = operands();
    BigInt factor(1);
    int previous = 0;
    for (const int count : counts) {
        for (; previous < count; ++previous) {
            factor *= 2;
            ASSERT_TRUE(factor.isNormalised());
        }
        SCOPED_TRACE(count);
        for (const BigInt& value : values) {
            ASSERT_TRUE(value.isNormalised());
            const auto original = Inspector::getLimbs(value);
            const bool negative = value.isNegative();
            SCOPED_TRACE(value.toStringDec());
            const BigInt left = value << count;
            ASSERT_TRUE(left.isNormalised());
            expectSameValue(left, value * factor);
            expectSameValue(left >> count, value);
            auto [quotient, remainder] = value.divmod(factor);
            ASSERT_TRUE(quotient.isNormalised());
            ASSERT_TRUE(remainder.isNormalised());
            if (negative && !remainder.isZero()) {
                --quotient;
                ASSERT_TRUE(quotient.isNormalised());
            }
            expectSameValue(value >> count, quotient);
            const int first = count / 2;
            const BigInt staged = value << first;
            ASSERT_TRUE(staged.isNormalised());
            expectSameValue(staged << (count - first), left);
            expectRoundTrip(left);
            expectRoundTrip(quotient);
            expectRepresentation(value, original, negative);
        }
    }
}
