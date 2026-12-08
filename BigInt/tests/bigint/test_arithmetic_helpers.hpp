#ifndef CSC_481_BIGINT_TEST_ARITHMETIC_HELPERS_HPP
#define CSC_481_BIGINT_TEST_ARITHMETIC_HELPERS_HPP

#include <charconv>
#include <cstddef>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <vector>

#include "test_helpers.hpp"

namespace bigint_test {

    /// @brief Checks an exact decimal oracle and its independently decoded limb representation.
    /// @param value Result under test.
    /// @param expected Independently established canonical decimal representation.
    inline void expectArithmeticValue(const BigInt& value, const std::string_view expected) {
        ASSERT_FALSE(expected.empty());
        const bool negative = expected.front() == '-';
        const std::size_t first = negative ? 1 : 0;
        ASSERT_GT(expected.size(), first);

        std::vector<limb_t> limbs;
        for (std::size_t end = expected.size(); end > first;) {
            const std::size_t start = end - first > LIMB_DIGITS ? end - LIMB_DIGITS : first;
            limb_t limb = 0;
            const auto parsed = std::from_chars(expected.data() + start, expected.data() + end, limb);
            ASSERT_EQ(parsed.ec, std::errc{});
            ASSERT_EQ(parsed.ptr, expected.data() + end);
            limbs.push_back(limb);
            end = start;
        }

        expectRepresentation(value, limbs, negative);
        ASSERT_TRUE(value.isNormalised());
        EXPECT_EQ(value.toStringDec(), expected);
    }

    /// @brief Verifies binary and compound arithmetic against an independent exact result.
    /// @tparam Binary Callable implementing the binary operation.
    /// @tparam Compound Callable implementing the corresponding compound assignment.
    /// @param left Decimal text for the left operand.
    /// @param right Decimal text for the right operand.
    /// @param expected Independently established canonical decimal result.
    /// @param binary Operation returning an independent BigInt from two const operands.
    /// @param compound Operation modifying the left operand and returning its reference.
    /// @note Also verifies return types, operand preservation, and independent result storage.
    template <typename Binary, typename Compound>
    void expectArithmeticCase(const std::string_view left, const std::string_view right,
                              const std::string_view expected, Binary binary, Compound compound) {
        static_assert(std::is_same_v<std::invoke_result_t<Binary, const BigInt&, const BigInt&>, BigInt>);
        static_assert(std::is_same_v<std::invoke_result_t<Compound, BigInt&, const BigInt&>, BigInt&>);

        SCOPED_TRACE(::testing::Message() << "lhs: " << left << ", rhs: " << right);
        const BigInt lhs(left), rhs(right);
        ASSERT_TRUE(lhs.isNormalised());
        ASSERT_TRUE(rhs.isNormalised());
        const auto lhsLimbs = Inspector::getLimbs(lhs);
        const auto rhsLimbs = Inspector::getLimbs(rhs);
        const bool lhsNegative = Inspector::getNegative(lhs);
        const bool rhsNegative = Inspector::getNegative(rhs);

        BigInt result = binary(lhs, rhs);
        expectArithmeticValue(result, expected);
        expectRepresentation(lhs, lhsLimbs, lhsNegative);
        expectRepresentation(rhs, rhsLimbs, rhsNegative);

        // Mutating a returned value must not affect either input.
        ASSERT_TRUE(result.setLimb(0, result.getLimb(0) == 0 ? 1 : 0));
        expectRepresentation(lhs, lhsLimbs, lhsNegative);
        expectRepresentation(rhs, rhsLimbs, rhsNegative);

        BigInt updated = lhs;
        BigInt& returned = compound(updated, rhs);
        EXPECT_EQ(&returned, &updated);
        expectArithmeticValue(updated, expected);
        expectRepresentation(lhs, lhsLimbs, lhsNegative);
        expectRepresentation(rhs, rhsLimbs, rhsNegative);
    }

    /// @brief Verifies arithmetic when both operands are the same object.
    /// @tparam Binary Callable implementing the binary operation.
    /// @tparam Compound Callable implementing the corresponding compound assignment.
    /// @param input Decimal text for the shared operand.
    /// @param expected Independently established canonical decimal result.
    /// @param binary Operation returning a BigInt from two const operands.
    /// @param compound Operation modifying the left operand and returning its reference.
    template <typename Binary, typename Compound>
    void expectSelfArithmetic(const std::string_view input, const std::string_view expected,
                              Binary binary, Compound compound) {
        SCOPED_TRACE(::testing::Message() << "self operand: " << input);
        BigInt value(input);
        ASSERT_TRUE(value.isNormalised());
        const auto limbs = Inspector::getLimbs(value);
        const bool negative = Inspector::getNegative(value);
        const BigInt& constant = value;

        expectArithmeticValue(binary(constant, constant), expected);
        expectRepresentation(value, limbs, negative);
        BigInt& returned = compound(value, value);
        EXPECT_EQ(&returned, &value);
        expectArithmeticValue(value, expected);
    }

}

#endif // CSC_481_BIGINT_TEST_ARITHMETIC_HELPERS_HPP
