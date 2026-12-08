#include <gtest/gtest.h>
#include <cmath>
#include <iomanip>
#include <ios>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <string_view>
#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

namespace {
    using bigint_test::Inspector;
    using bigint_test::expectRepresentation;

    template <typename T>
    void checkFloatBoundary(const T value, const int expected) {
        const BigInt constructed(value);
        ASSERT_TRUE(constructed.isNormalised());
        EXPECT_EQ(constructed, expected);
        BigInt assigned;
        Inspector::load(assigned, {42, 0}, true);
        assigned = value;
        ASSERT_TRUE(assigned.isNormalised());
        expectRepresentation(assigned, Inspector::getLimbs(constructed), constructed.isNegative());
    }

    template <typename T>
    void checkAroundOne() {
        for (const T sign : {T(1), T(-1)}) {
            const int expected = sign > 0 ? 1 : -1;
            checkFloatBoundary(std::nextafter(sign, T(0)), 0);
            checkFloatBoundary(sign, expected);
            checkFloatBoundary(std::nextafter(sign, T(2) * sign), expected);
        }
    }

    // The base streambuf rejects output (including writes through xsputn).
    class RejectingOutputBuffer : public std::streambuf {};
}

TEST(BigintBoundaryValidation, FloatingPointValuesAdjacentToOne) {
    checkAroundOne<float>();
    checkAroundOne<double>();
    checkAroundOne<long double>();
}

TEST(BigintBoundaryValidation, TextUsesExplicitStringViewExtent) {
    constexpr char invalid[] = {'1', '2', '\0', '3'};
    const std::string_view embeddedNull(invalid, sizeof(invalid));
    EXPECT_THROW(static_cast<void>(BigInt(embeddedNull)), std::invalid_argument);
    BigInt value;
    Inspector::load(value, {42, 0}, true);
    EXPECT_THROW(value = embeddedNull, std::invalid_argument);
    expectRepresentation(value, {42, 0}, true);

    constexpr char slice[] = {'x', '-', '1', '2', '3', 'y'};
    const std::string_view bounded(slice + 1, 4);
    const BigInt constructed(bounded);
    expectRepresentation(constructed, {123}, true);
    value = bounded;
    expectRepresentation(value, {123}, true);
    ASSERT_TRUE(value.isNormalised());
    EXPECT_EQ(value, bounded);
    EXPECT_FALSE(value == embeddedNull);
    EXPECT_EQ(value <=> embeddedNull, std::partial_ordering::unordered);
}

TEST(BigintBoundaryValidation, MaximumScientificPrecisionOnlyAllocatesWhenNeeded) {
    constexpr auto precision = std::numeric_limits<std::size_t>::max();
    const BigInt positive(42);
    const BigInt negative(-42);
    const BigInt zero(0);
    EXPECT_EQ(positive.toStringSci(precision, false), "4.2e+1");
    EXPECT_EQ(negative.toStringSci(precision, false), "-4.2e+1");
    EXPECT_THROW(static_cast<void>(positive.toStringSci(precision, true)), std::length_error);
    EXPECT_THROW(static_cast<void>(negative.toStringSci(precision, true)), std::length_error);
    EXPECT_THROW(static_cast<void>(zero.toStringSci(precision, false)), std::length_error);
    EXPECT_THROW(static_cast<void>(zero.toStringSci(precision, true)), std::length_error);
    expectRepresentation(positive, {42}, false);
    expectRepresentation(negative, {42}, true);
    expectRepresentation(zero, {0}, false);
}

TEST(BigintBoundaryValidation, StreamFieldLayoutFollowsStringInsertion) {
    const BigInt value(-42);
    std::ostringstream stream;
    stream << std::setfill('_') << std::right << std::setw(6) << value
           << '|' << std::left << std::setw(6) << value << '|' << value;
    EXPECT_EQ(stream.str(), "___-42|-42___|-42");
    EXPECT_EQ(stream.width(), 0);
    expectRepresentation(value, {42}, true);
}

TEST(BigintBoundaryValidation, OutputFailurePreservesBigIntRepresentation) {
    const BigInt value("-123456789012345678901");
    const auto limbs = Inspector::getLimbs(value);
    RejectingOutputBuffer buffer;
    std::ostream stream(&buffer);
    stream << value;
    EXPECT_TRUE(stream.bad());
    expectRepresentation(value, limbs, true);

    stream.clear();
    stream.exceptions(std::ios::badbit | std::ios::failbit);
    EXPECT_THROW(stream << value, std::ios_base::failure);
    EXPECT_TRUE(stream.bad());
    expectRepresentation(value, limbs, true);
}
