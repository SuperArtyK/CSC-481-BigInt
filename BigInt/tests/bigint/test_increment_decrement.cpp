#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include "bigint/bigint.hpp"
#include "test_arithmetic_helpers.hpp"

namespace {

using bigint_test::expectArithmeticValue;
using bigint_test::expectRepresentation;
using bigint_test::Inspector;

static_assert(std::same_as<decltype(++std::declval<BigInt&>()), BigInt&>);
static_assert(std::same_as<decltype(--std::declval<BigInt&>()), BigInt&>);
static_assert(std::same_as<decltype(std::declval<BigInt&>()++), BigInt>);
static_assert(std::same_as<decltype(std::declval<BigInt&>()--), BigInt>);

// Check the same transition through both operator forms.
template <typename Prefix, typename Postfix>
void expectTransition(const std::string_view input, const std::string_view expected,
                      Prefix prefix, Postfix postfix) {
    {
        SCOPED_TRACE("prefix");
        BigInt value(input);
        expectArithmeticValue(value, input);
        BigInt& returned = prefix(value);
        EXPECT_EQ(&returned, &value);
        expectArithmeticValue(value, expected);
        expectArithmeticValue(returned, expected);
    }
    {
        SCOPED_TRACE("postfix");
        BigInt value(input);
        expectArithmeticValue(value, input);
        BigInt previous = postfix(value);
        expectArithmeticValue(value, expected);
        expectArithmeticValue(previous, input);

        // Changing the operand must not change the returned previous value.
        ASSERT_TRUE(value.setLimb(0, value.getLimb(0) == 0 ? 1 : 0));
        expectArithmeticValue(previous, input);
        const auto updatedLimbs = Inspector::getLimbs(value);
        const bool updatedNegative = Inspector::getNegative(value);

        // Changing the returned previous value must not change the operand.
        ASSERT_TRUE(previous.setLimb(0, previous.getLimb(0) == 0 ? 1 : 0));
        expectRepresentation(value, updatedLimbs, updatedNegative);
        EXPECT_TRUE(value.isNormalised());
        EXPECT_TRUE(previous.isNormalised());
    }
}

void expectIncrementDecrement(const std::string_view input,
                              const std::string_view incremented,
                              const std::string_view decremented) {
    SCOPED_TRACE(::testing::Message() << "input: " << input);
    {
        SCOPED_TRACE("increment");
        expectTransition(input, incremented,
            [](BigInt& value) -> BigInt& { return ++value; },
            [](BigInt& value) { return value++; });
    }
    {
        SCOPED_TRACE("decrement");
        expectTransition(input, decremented,
            [](BigInt& value) -> BigInt& { return --value; },
            [](BigInt& value) { return value--; });
    }
}

} // namespace

TEST(BigintIncrementDecrement, ZeroAndSignTransitions) {
    expectIncrementDecrement("-2", "-1", "-3");
    expectIncrementDecrement("-1", "0", "-2");
    expectIncrementDecrement("0", "1", "-1");
    expectIncrementDecrement("1", "2", "0");
    expectIncrementDecrement("2", "3", "1");
}

TEST(BigintIncrementDecrement, LimbBoundaries) {
    expectIncrementDecrement("999999999999999999", "1000000000000000000", "999999999999999998");
    expectIncrementDecrement("1000000000000000000", "1000000000000000001", "999999999999999999");
    expectIncrementDecrement("1000000000000000001", "1000000000000000002", "1000000000000000000");
    expectIncrementDecrement("-999999999999999999", "-999999999999999998", "-1000000000000000000");
    expectIncrementDecrement("-1000000000000000000", "-999999999999999999", "-1000000000000000001");
    expectIncrementDecrement("-1000000000000000001", "-1000000000000000000", "-1000000000000000002");
}

TEST(BigintIncrementDecrement, MultiLimbValues) {
    expectIncrementDecrement("1234567890123456789012345678901234567890",
                             "1234567890123456789012345678901234567891",
                             "1234567890123456789012345678901234567889");
    expectIncrementDecrement("-1234567890123456789012345678901234567890",
                             "-1234567890123456789012345678901234567889",
                             "-1234567890123456789012345678901234567891");

    // Propagation through the lower limb while the high magnitude remains nonzero.
    expectIncrementDecrement("7000000000000000000", "7000000000000000001", "6999999999999999999");
    expectIncrementDecrement("6999999999999999999", "7000000000000000000", "6999999999999999998");
    expectIncrementDecrement("-7000000000000000000", "-6999999999999999999", "-7000000000000000001");
    expectIncrementDecrement("-6999999999999999999", "-6999999999999999998", "-7000000000000000000");
}

TEST(BigintIncrementDecrement, LongCarryAndBorrowChains) {
    constexpr std::size_t digits = 100 * LIMB_DIGITS;
    const std::string nines(digits, '9');
    const std::string belowNines = std::string(digits - 1, '9') + '8';
    const std::string power = "1" + std::string(digits, '0');
    const std::string abovePower = "1" + std::string(digits - 1, '0') + '1';

    // Exact decimal oracles, independent of BigInt arithmetic.
    expectIncrementDecrement(nines, power, belowNines);
    expectIncrementDecrement(power, abovePower, nines);
    expectIncrementDecrement("-" + nines, "-" + belowNines, "-" + power);
    expectIncrementDecrement("-" + power, "-" + nines, "-" + abovePower);
}

TEST(BigintIncrementDecrement, ReferenceAndCompoundExpressions) {
    BigInt value = 0;

    BigInt& incremented = ++(++value);
    EXPECT_EQ(&incremented, &value);
    expectArithmeticValue(value, "2");

    BigInt& decremented = --(--value);
    EXPECT_EQ(&decremented, &value);
    expectArithmeticValue(value, "0");

    (++value) = 42;
    expectArithmeticValue(value, "42");
    (--value) = -42;
    expectArithmeticValue(value, "-42");

    // Prefix returns the same object, so these compound operands alias.
    value = 5;
    value += ++value;
    expectArithmeticValue(value, "12");
    value -= --value;
    expectArithmeticValue(value, "0");

    // Postfix yields a distinct previous value, not an alias of the operand.
    value = 5;
    value += value++;
    expectArithmeticValue(value, "11");
    value = 5;
    value -= value--;
    expectArithmeticValue(value, "-1");
}
