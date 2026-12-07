#include <gtest/gtest.h>

#include <concepts>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <type_traits>

#include "bigint/bigint.hpp"
#include "test_arithmetic_helpers.hpp"

using bigint_test::expectArithmeticValue;
using bigint_test::expectRepresentation;
using bigint_test::Inspector;

namespace {

constexpr auto add = [](BigInt& lhs, auto rhs) -> decltype(auto) { return lhs += rhs; };
constexpr auto subtract = [](BigInt& lhs, auto rhs) -> decltype(auto) { return lhs -= rhs; };
constexpr auto multiply = [](BigInt& lhs, auto rhs) -> decltype(auto) { return lhs *= rhs; };
constexpr auto divide = [](BigInt& lhs, auto rhs) -> decltype(auto) { return lhs /= rhs; };
constexpr auto remainder = [](BigInt& lhs, auto rhs) -> decltype(auto) { return lhs %= rhs; };

// Pass the integral operand directly to the operator, not an explicitly constructed BigInt.
template <std::integral T, typename Operation>
void check(std::string_view left, T rhs, std::string_view expected, Operation operation) {
    static_assert(std::is_same_v<std::invoke_result_t<Operation, BigInt&, T>, BigInt&>);
    SCOPED_TRACE(::testing::Message() << "lhs: " << left << ", rhs: " << +rhs
        << ", expected: " << expected);

    BigInt value(left);
    ASSERT_TRUE(value.isNormalised());
    BigInt& returned = operation(value, rhs);
    EXPECT_EQ(&returned, &value);
    expectArithmeticValue(value, expected);
}

template <std::integral T>
void checkAll(std::string_view left, T rhs, std::string_view sum,
              std::string_view difference, std::string_view product,
              std::string_view quotient, std::string_view modulus) {
    check(left, rhs, sum, add);
    check(left, rhs, difference, subtract);
    check(left, rhs, product, multiply);
    check(left, rhs, quotient, divide);
    check(left, rhs, modulus, remainder);
}

template <std::integral T>
void checkSmallIntegral() {
    checkAll("17", T{3}, "20", "14", "51", "5", "2");
    checkAll("-17", T{3}, "-14", "-20", "-51", "-5", "-2");
    if constexpr (std::is_signed_v<T>) {
        checkAll("17", T{-3}, "14", "20", "-51", "-5", "2");
        checkAll("-17", T{-3}, "-20", "-14", "51", "5", "-2");
    }
}

template <std::integral T>
void checkZeroDivisor(std::string_view input) {
    BigInt value(input);
    ASSERT_TRUE(value.isNormalised());
    const auto limbs = Inspector::getLimbs(value);
    const bool negative = Inspector::getNegative(value);
    const T zero{};

    EXPECT_THROW(static_cast<void>(value /= zero), std::domain_error);
    expectRepresentation(value, limbs, negative);
    ASSERT_TRUE(value.isNormalised());

    EXPECT_THROW(static_cast<void>(value %= zero), std::domain_error);
    expectRepresentation(value, limbs, negative);
    EXPECT_TRUE(value.isNormalised());
}

} // namespace

TEST(BigintArithmeticIntegralCompound, StandardSignedAndUnsignedTypes) {
    checkSmallIntegral<signed char>();
    checkSmallIntegral<unsigned char>();
    checkSmallIntegral<short>();
    checkSmallIntegral<unsigned short>();
    checkSmallIntegral<int>();
    checkSmallIntegral<unsigned int>();
    checkSmallIntegral<long>();
    checkSmallIntegral<unsigned long>();
    checkSmallIntegral<long long>();
    checkSmallIntegral<unsigned long long>();
}

TEST(BigintArithmeticIntegralCompound, CharacterAndBooleanTypes) {
    checkSmallIntegral<char>();
    checkSmallIntegral<wchar_t>();
    checkSmallIntegral<char8_t>();
    checkSmallIntegral<char16_t>();
    checkSmallIntegral<char32_t>();

    checkAll("-17", true, "-16", "-18", "-17", "-17", "0");
    check("-17", false, "-17", add);
    check("-17", false, "-17", subtract);
    check("-17", false, "0", multiply);
}

TEST(BigintArithmeticIntegralCompound, ZeroAndUnitOperands) {
    check("-1000000000000000001", 0, "-1000000000000000001", add);
    check("-1000000000000000001", 0U, "-1000000000000000001", subtract);
    check("-1000000000000000001", 0LL, "0", multiply);
    checkAll("0", -1, "-1", "1", "0", "0", "0");
    checkAll("-1000000000000000001", -1,
        "-1000000000000000002", "-1000000000000000000",
        "1000000000000000001", "1000000000000000001", "0");
}

TEST(BigintArithmeticIntegralCompound, IntegralLimitsBeyondOneLimb) {
    // Exact expectations calculated independently with Python integers.
    constexpr std::string_view left = "18446744073709551617";
    checkAll(left, std::numeric_limits<std::int64_t>::min(),
        "9223372036854775809", "27670116110564327425",
        "-170141183460469231740910675752738881536", "-2", "1");
    checkAll(left, std::numeric_limits<std::int64_t>::max(),
        "27670116110564327424", "9223372036854775810",
        "170141183460469231722463931679029329919", "2", "3");
    checkAll(left, std::numeric_limits<std::uint64_t>::max(),
        "36893488147419103232", "2",
        "340282366920938463463374607431768211455", "1", "2");
}

TEST(BigintArithmeticIntegralCompound, ZeroDivisorPreservesDestination) {
    for (const auto input : {"0", "42", "-42", "1000000000000000001", "-1000000000000000001"}) {
        SCOPED_TRACE(input);
        checkZeroDivisor<int>(input);
        checkZeroDivisor<unsigned long long>(input);
        checkZeroDivisor<bool>(input);
    }
}

TEST(BigintArithmeticIntegralCompound, ChainedAssignmentsReturnDestination) {
    BigInt value("999999999999999999");
    BigInt& returned = (((((value += 1) *= 3U) -= 2L) /= 2ULL) %= 7);
    EXPECT_EQ(&returned, &value);
    expectArithmeticValue(value, "4");
}
