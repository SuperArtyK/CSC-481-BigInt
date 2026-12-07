#include <gtest/gtest.h>
#include <deque>
#include <ios>
#include <iostream>
#include <streambuf>
#include <type_traits>
#include <utility>
#include <vector>
#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

using bigint_test::Inspector;
using bigint_test::expectRepresentation;

static_assert(std::is_nothrow_move_constructible_v<BigInt> ==
    (DEBUGMODE == 0 && std::is_nothrow_move_constructible_v<std::deque<limb_t>>));

TEST(BigintAssignment, MoveSelfAssignmentPreservesRawRepresentations) {
    BigInt value;
    Inspector::load(value, {0}, true);
    BigInt& alias = value;
    EXPECT_EQ(&(value = std::move(alias)), &value);
    expectRepresentation(value, {0}, true);
    EXPECT_FALSE(value.isNormalised());

    Inspector::load(value, {42, 0, 0}, true);
    EXPECT_EQ(&(value = std::move(alias)), &value);
    expectRepresentation(value, {42, 0, 0}, true);
    EXPECT_FALSE(value.isNormalised());
}

TEST(BigintConstruction, MoveSourceRemainingRepresentationCanBeCopied) {
    BigInt source;
    Inspector::load(source, {123, 456, 0}, true);
    const BigInt destination(std::move(source));
    const auto remaining = Inspector::getLimbs(source);
    const bool negative = Inspector::getNegative(source);

    const BigInt copy(source);
    BigInt assigned;
    assigned = source;
    expectRepresentation(copy, remaining, negative);
    expectRepresentation(assigned, remaining, negative);
    expectRepresentation(source, remaining, negative);
    expectRepresentation(destination, {123, 456, 0}, true);
}

#if DEBUGMODE
namespace {
    // The base streambuf rejects writes. Keep the failing buffer and exception
    // mask scoped so GoogleTest and subsequent tests use the original stream.
    class FailedDiagnosticOutput {
        struct FailingBuffer : std::streambuf {} buffer;
        std::streambuf* oldBuffer = std::cout.rdbuf();
        std::ios::iostate oldState = std::cout.rdstate();
        std::ios::iostate oldExceptions = std::cout.exceptions();

    public:
        FailedDiagnosticOutput() {
            std::cout.exceptions(std::ios::goodbit);
            std::cout.rdbuf(&buffer);
            std::cout.exceptions(std::ios::badbit | std::ios::failbit);
        }

        ~FailedDiagnosticOutput() {
            std::cout.exceptions(std::ios::goodbit);
            std::cout.rdbuf(oldBuffer);
            std::cout.clear(oldState);
            std::cout.exceptions(oldExceptions);
        }

        FailedDiagnosticOutput(const FailedDiagnosticOutput&) = delete;
        FailedDiagnosticOutput& operator=(const FailedDiagnosticOutput&) = delete;
    };

    template <typename F>
    bool diagnosticThrows(F&& action) {
        FailedDiagnosticOutput output;
        try {
            std::forward<F>(action)();
        }
        catch (const std::ios_base::failure&) {
            return true;
        }
        return false;
    }
}

TEST(BigintAssignment, MoveDiagnosticExceptionPreservesRepresentations) {
    ASSERT_TRUE(std::cout.good());
    BigInt source;
    BigInt destination;
    Inspector::load(source, {123, 0}, true);
    Inspector::load(destination, {42}, false);

    EXPECT_TRUE(diagnosticThrows([&] { destination = std::move(source); }));
    expectRepresentation(source, {123, 0}, true);
    expectRepresentation(destination, {42}, false);

    BigInt& alias = source;
    EXPECT_TRUE(diagnosticThrows([&] { source = std::move(alias); }));
    expectRepresentation(source, {123, 0}, true);

    destination = std::move(source);
    expectRepresentation(destination, {123, 0}, true);
}

TEST(BigintConstruction, MoveDiagnosticExceptionLeavesSourceUsable) {
    ASSERT_TRUE(std::cout.good());
    BigInt source;
    Inspector::load(source, {123, 456}, true);

    EXPECT_TRUE(diagnosticThrows([&] {
        static_cast<void>(BigInt(std::move(source)));
    }));

    // The move may have transferred storage before logging failed. Its exact
    // remaining representation is unspecified, but it must still be usable.
    const auto remaining = Inspector::getLimbs(source);
    const bool negative = Inspector::getNegative(source);
    const BigInt copy(source);
    expectRepresentation(copy, remaining, negative);
    source = 42;
    expectRepresentation(source, {42}, false);
}
#endif
