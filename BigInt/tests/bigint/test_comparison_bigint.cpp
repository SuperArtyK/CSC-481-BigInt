#include <gtest/gtest.h>

#include <compare>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <stdexcept>

#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

using bigint_test::expectComparisons;
using bigint_test::expectRepresentation;
using tester = bigint_test::Inspector;
using Order = std::strong_ordering;

TEST(BigintComparison, OrderedRepresentations) {
    struct Case {
        std::initializer_list<limb_t> limbs;
        bool negative;
    };
    // Strictly increasing numerical order, independent of construction and comparison.
    const Case cases[]{
        {{1, 0, 1}, true}, {{STORAGE_MAX, STORAGE_MAX}, true},
        {{1, 1}, true}, {{0, 1}, true}, {{STORAGE_MAX}, true},
        {{42}, true}, {{1}, true}, {{0}, false}, {{1}, false},
        {{42}, false}, {{STORAGE_MAX}, false}, {{0, 1}, false},
        {{1, 1}, false}, {{STORAGE_MAX, STORAGE_MAX}, false},
        {{0, 0, 1}, false}, {{1, 0, 1}, false}, {{0, 1, 1}, false},
        {{0, 0, 2}, false}
    };

    for (std::size_t i = 0; i < std::size(cases); ++i) {
        for (std::size_t j = i; j < std::size(cases); ++j) {
            SCOPED_TRACE(::testing::Message() << "case indices: " << i << ", " << j);
            BigInt lhs, rhs;
            tester::load(lhs, cases[i].limbs, cases[i].negative);
            tester::load(rhs, cases[j].limbs, cases[j].negative);
            expectComparisons(lhs, rhs, i == j ? Order::equal : Order::less);
        }
    }
}

TEST(BigintComparison, MostSignificantDifferenceTakesPriority) {
    BigInt lhs, rhs;
    tester::load(lhs, {STORAGE_MAX, 1, 5}, false);
    tester::load(rhs, {0, 2, 5}, false);
    expectComparisons(lhs, rhs, Order::less);
    lhs.setNegative(true);
    rhs.setNegative(true);
    expectComparisons(lhs, rhs, Order::greater);

    tester::load(lhs, {STORAGE_MAX, STORAGE_MAX, 5}, false);
    tester::load(rhs, {0, 0, 6}, false);
    expectComparisons(lhs, rhs, Order::less);
    lhs.setNegative(true);
    rhs.setNegative(true);
    expectComparisons(lhs, rhs, Order::greater);
}

TEST(BigintComparison, SelfComparisonAndIndependentCopies) {
    const BigInt zero;
    const BigInt positive{"123456789012345678901234567890123456789"};
    const BigInt negative = -positive;
    for (const BigInt* value : {&zero, &positive, &negative}) {
        expectComparisons(*value, *value, Order::equal);
        const BigInt copy = *value;
        expectComparisons(*value, copy, Order::equal);
    }
}

TEST(BigintComparison, CheckedOrderingRejectsNonNormalisedOperands) {
    const BigInt valid{42};
    struct Case { std::initializer_list<limb_t> limbs; bool negative; };
    const Case cases[]{ {{}, false}, {{0}, true}, {{42, 0}, false} };
    for (const auto& c : cases) {
        BigInt invalid;
        tester::load(invalid, c.limbs, c.negative);
        ASSERT_FALSE(invalid.isNormalised());
        EXPECT_THROW(static_cast<void>(valid <=> invalid), std::logic_error);
        EXPECT_THROW(static_cast<void>(invalid <=> valid), std::logic_error);
        expectRepresentation(invalid, c.limbs, c.negative);
        expectRepresentation(valid, {42}, false);
    }
}
