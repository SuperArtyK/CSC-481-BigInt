#include <gtest/gtest.h>

#include <compare>
#include <stdexcept>
#include <string>
#include <string_view>

#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

using bigint_test::expectComparisons;
using bigint_test::expectRepresentation;
using tester = bigint_test::Inspector;
using Order = std::partial_ordering;

TEST(BigintStringComparison, ExactNumericTextIncludingFractions) {
    struct Case {
        std::string_view lhs;
        std::string_view rhs;
        Order expected;
    };
    const Case cases[]{
        {"0", "0", Order::equivalent},
        {"0", "-000.0000", Order::equivalent},
        {"0", "-.000", Order::equivalent},
        {"0", "000.", Order::equivalent},
        {"0", ".0001", Order::less},
        {"0", "-.0001", Order::greater},
        {"1", "+.999", Order::greater},
        {"-1", "-.999", Order::less},
        {"1", "-0", Order::greater},
        {"-1", "0", Order::less},
        {"42", " \t+00042.000 \t", Order::equivalent},
        {"-42", " -00042.000\t", Order::equivalent},
        {"42", "42.", Order::equivalent},
        {"42", "42.00001", Order::less},
        {"-42", "-42.00001", Order::greater},
        {"42", "41.999999", Order::greater},
        {"-42", "-41.999999", Order::less},
        {"42", "43.1", Order::less},
        {"-42", "-43.1", Order::greater},
        {"42", "-42.75", Order::greater},
        {"-42", "42.75", Order::less},
        {"9", "10", Order::less},
        {"-9", "-10", Order::greater},
        {"999999999999999999", "1000000000000000000", Order::less},
        {"1000000000000000000", "999999999999999999.999", Order::greater},
        {"1000000000000000000", "1000000000000000000.0001", Order::less},
        {"-1000000000000000000", "-1000000000000000000.0001", Order::greater},
        {"1000000000000000001", "0001000000000000000001.000", Order::equivalent},
        {"1000000000000000001", "1000000000000000002", Order::less},
        {"1000000000000000001", "1000000000000000000", Order::greater},
        {"1000000000000000000000000000000000000", "999999999999999999999999999999999999", Order::greater},
        {"-1000000000000000000000000000000000000", "-999999999999999999999999999999999999", Order::less}
    };
    for (const auto& c : cases) {
        SCOPED_TRACE(::testing::Message() << c.lhs << " vs " << ::testing::PrintToString(c.rhs));
        expectComparisons(BigInt{c.lhs}, c.rhs, c.expected);
    }
}

TEST(BigintStringComparison, InvalidTextIsUnordered) {
    const std::string_view cases[]{
        "", " ", "\t", " \t ", "+", "-", ".", "+.", "-.", "++1", "--1", "+-1", "-+1",
        "1.2.3", "1..", "1e3", "1E3", "1,000", "0x10", "12x", "x12",
        "1 2", "1\t2", "\n1", "1\r", "\f", "\v", "\n", "1\n2", "-000.00x",
        "nan", "inf", "-Infinity", std::string_view{"12\0.3", 5}, std::string_view{"1\xC2\xA0", 3}
    };
    for (const int lhs : {-42, 0, 42}) {
        const BigInt value{lhs};
        for (const auto rhs : cases) {
            SCOPED_TRACE(::testing::Message() << lhs << " vs " << ::testing::PrintToString(rhs));
            expectComparisons(value, rhs, Order::unordered);
        }
    }
}

TEST(BigintStringComparison, LongTextAndLateDifferences) {
    const std::string magnitude = "1" + std::string(4998, '2') + "5";
    const BigInt positive{std::string_view{magnitude}};
    const BigInt negative = -positive;
    expectComparisons(positive, std::string_view{magnitude}, Order::equivalent);
    expectComparisons(negative, "-" + magnitude, Order::equivalent);
    for (const std::size_t pos : {std::size_t{0}, magnitude.size() / 2, magnitude.size() - 1}) {
        SCOPED_TRACE(pos);
        std::string greater = magnitude;
        ++greater[pos];
        expectComparisons(positive, std::string_view{greater}, Order::less);
        expectComparisons(negative, "-" + greater, Order::greater);
    }
    const std::string fraction = "." + std::string(4096, '0') + "1";
    expectComparisons(positive, magnitude + fraction, Order::less);
    expectComparisons(negative, "-" + magnitude + fraction, Order::greater);
    expectComparisons(positive, std::string(4096, '0') + magnitude + ".000", Order::equivalent);
    expectComparisons(positive, magnitude + fraction + "x", Order::unordered);
}

TEST(BigintStringComparison, AcceptsStringOperandFormsAndBoundedViews) {
    const BigInt value{42};
    expectComparisons(value, "42", Order::equivalent);
    const char* ptr = "42.5";
    expectComparisons(value, ptr, Order::less);
    const std::string text = "-42";
    expectComparisons(value, text, Order::greater);
    const std::string backing = "x+00042.000y";
    const std::string_view slice{backing.data() + 1, backing.size() - 2};
    expectComparisons(value, slice, Order::equivalent);
}

TEST(BigintStringComparison, CheckedOperationsRejectNonNormalisedOperands) {
    BigInt invalid;
    tester::load(invalid, {42, 0}, false);
    for (const std::string_view rhs : {std::string_view{"42"}, std::string_view{"invalid"}}) {
        EXPECT_THROW(static_cast<void>(invalid <=> rhs), std::logic_error);
        EXPECT_THROW(static_cast<void>(rhs <=> invalid), std::logic_error);
        EXPECT_THROW(static_cast<void>(invalid == rhs), std::logic_error);
        EXPECT_THROW(static_cast<void>(rhs == invalid), std::logic_error);
        expectRepresentation(invalid, {42, 0}, false);
    }
}
