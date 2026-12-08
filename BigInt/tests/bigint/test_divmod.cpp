#include <concepts>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>

#include "test_arithmetic_helpers.hpp"

using bigint_test::Inspector;
using bigint_test::expectArithmeticValue;
using bigint_test::expectRepresentation;

namespace {
void expectDivMod(std::string_view left, std::string_view right,
                  std::string_view quotient, std::string_view remainder) {
    SCOPED_TRACE(::testing::Message() << "lhs: " << left << ", rhs: " << right);
    const BigInt a(left), b(right);
    const auto aLimbs = Inspector::getLimbs(a);
    const auto bLimbs = Inspector::getLimbs(b);
    const bool aNegative = Inspector::getNegative(a);
    const bool bNegative = Inspector::getNegative(b);

    static_assert(std::same_as<decltype(a.divmod(b)), bigint::DivModResult>);
    auto result = a.divmod(b);
    expectArithmeticValue(result.quotient, quotient);
    expectArithmeticValue(result.remainder, remainder);
    EXPECT_EQ(result.quotient, a / b);
    EXPECT_EQ(result.remainder, a % b);
    EXPECT_EQ(b * result.quotient + result.remainder, a);
    const BigInt absR = result.remainder.isNegative() ? -result.remainder : result.remainder;
    const BigInt absB = b.isNegative() ? -b : b;
    EXPECT_LT(absR, absB);
    if (!result.remainder.isZero()) EXPECT_EQ(result.remainder.isNegative(), aNegative);

    BigInt updated = a;
    EXPECT_EQ(&(updated /= b), &updated);
    expectArithmeticValue(updated, quotient);
    updated = a;
    EXPECT_EQ(&(updated %= b), &updated);
    expectArithmeticValue(updated, remainder);

    // Output objects must not alias each other or either operand.
    result.quotient = 42;
    expectArithmeticValue(result.remainder, remainder);
    result.remainder = -13;
    expectArithmeticValue(result.quotient, "42");
    expectRepresentation(a, aLimbs, aNegative);
    expectRepresentation(b, bLimbs, bNegative);
}
}

TEST(BigintDivMod, IndependentDecimalOracles) {
    // Expected results generated using exact integer arithmetic, with
    // quotient truncated toward zero and remainder inheriting the dividend sign.
    expectDivMod("0", "7",
                 "0", "0");
    expectDivMod("0", "-7",
                 "0", "0");
    expectDivMod("100", "7",
                 "14", "2");
    expectDivMod("-100", "7",
                 "-14", "-2");
    expectDivMod("100", "-7",
                 "-14", "2");
    expectDivMod("-100", "-7",
                 "14", "-2");
    expectDivMod("3", "7",
                 "0", "3");
    expectDivMod("-3", "7",
                 "0", "-3");
    expectDivMod("3", "-7",
                 "0", "3");
    expectDivMod("-3", "-7",
                 "0", "-3");
    expectDivMod("7", "7",
                 "1", "0");
    expectDivMod("7", "-7",
                 "-1", "0");
    expectDivMod("-7", "7",
                 "-1", "0");
    expectDivMod("-7", "-7",
                 "1", "0");
    expectDivMod("100", "10",
                 "10", "0");
    expectDivMod("-100", "10",
                 "-10", "0");
    expectDivMod("100", "-10",
                 "-10", "0");
    expectDivMod("-100", "-10",
                 "10", "0");
    expectDivMod("999999999999999999", "1",
                 "999999999999999999", "0");
    expectDivMod("-1000000000000000001", "-1",
                 "1000000000000000001", "0");
    expectDivMod("1000000000000000000", "999999999999999999",
                 "1", "1");
    expectDivMod("1000000000000000001", "1000000000000000000",
                 "1", "1");
    expectDivMod("1000000000000000000000000000000000001", "1000000000000000000",
                 "1000000000000000000", "1");
    expectDivMod("1000000000000000000000000000000000000", "1000000000000000001",
                 "999999999999999999", "1");
    expectDivMod("123456789012345678901234567890123456789", "9876543210987654321",
                 "12499999886093750001", "5420524680542052468");
    expectDivMod("-1000000000000000000000000000000000000000000000000000001000000000000000000000000000000001234", "10000000000000000000000000000000000013",
                 "-99999999999999999999999999999999999870000000000000000", "-1000000000000000001690000000000001234");
    expectDivMod("1000000000000000000000000000000000000000000000000000001000000000000000000000000000000001234", "-10000000000000000000000000000000000013",
                 "-99999999999999999999999999999999999870000000000000000", "1000000000000000001690000000000001234");
    expectDivMod("1000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000012345", "1000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000321",
                 "999999999999999999999999999999999999999999999999999999999999999999999999", "999999999999999999999999999999999679000000000000000000000000000000000000000000000000000000000000000000012666");
    expectDivMod("1000000000000000000000000000000000000", "10000000000000000000000000000000000000000",
                 "0", "1000000000000000000000000000000000000");
}

TEST(BigintDivMod, DeterministicNativeIntegerOracle) {
    std::mt19937_64 rng(0xD1A0DULL);
    std::uniform_int_distribution<std::int64_t> dist(-1000000000, 1000000000);
    for (int i = 0; i < 128; ++i) {
        const auto a = dist(rng);
        auto b = dist(rng);
        if (b == 0) b = 1;
        expectDivMod(std::to_string(a), std::to_string(b),
                     std::to_string(a / b), std::to_string(a % b));
    }
}

TEST(BigintDivMod, SelfAliasingAndStructuredBinding) {
    for (const std::string_view input : {"1", "-1", "123456789012345678901", "-123456789012345678901"}) {
        const BigInt value(input);
        const auto limbs = Inspector::getLimbs(value);
        const bool negative = Inspector::getNegative(value);
        const auto [q, r] = value.divmod(value);
        expectArithmeticValue(q, "1");
        expectArithmeticValue(r, "0");
        expectRepresentation(value, limbs, negative);
    }
    const auto [q, r] = BigInt(-100).divmod(7);
    expectArithmeticValue(q, "-14");
    expectArithmeticValue(r, "-2");
}

TEST(BigintDivMod, ZeroDivisorPreservesOperands) {
    const BigInt zero(0);
    for (const std::string_view input : {"0", "1", "-123456789012345678901"}) {
        BigInt value(input);
        const auto limbs = Inspector::getLimbs(value);
        const bool negative = Inspector::getNegative(value);
        EXPECT_THROW((void)value.divmod(zero), std::domain_error);
        EXPECT_THROW((void)(value / zero), std::domain_error);
        EXPECT_THROW((void)(value % zero), std::domain_error);
        EXPECT_THROW(value /= zero, std::domain_error);
        expectRepresentation(value, limbs, negative);
        EXPECT_THROW(value %= zero, std::domain_error);
        expectRepresentation(value, limbs, negative);
        expectArithmeticValue(zero, "0");
    }
    EXPECT_THROW((void)zero.divmod(zero), std::domain_error);
}
