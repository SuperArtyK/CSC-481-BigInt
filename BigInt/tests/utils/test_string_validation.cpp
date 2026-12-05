#include <gtest/gtest.h>

#include <array>
#include <string>
#include <string_view>

#include "bigint/utils.hpp"

namespace {

using Status = bigint::StrValidation::ValStatus;

struct ValidCase {
    std::string_view input;
    std::string_view integer;
    std::string_view fraction;
    bool negative;
};

} // namespace

TEST(StringValidation, ValidCanonicalDecimalComponents) {
    constexpr std::array cases{
        ValidCase{"0", "0", "", false},
        ValidCase{"-0", "0", "", false},
        ValidCase{"+0000", "0", "", false},
        ValidCase{"-000.0000", "0", "", false},
        ValidCase{"000.", "0", "", false},
        ValidCase{"+000123", "123", "", false},
        ValidCase{"  -00123.4500\t", "123", "45", true},
        ValidCase{".5", "0", "5", false},
        ValidCase{"-.000", "0", "", false},
        ValidCase{"-.00500", "0", "005", true},
        ValidCase{"-000.0010", "0", "001", true},
        ValidCase{"5.", "5", "", false},
        ValidCase{"+.7", "0", "7", false},
        ValidCase{"123.000", "123", "", false},
        ValidCase{"-123.000", "123", "", true},
        ValidCase{"123.0010", "123", "001", false},
        ValidCase{"00010203.0100200", "10203", "01002", false},
        ValidCase{"\t 42 \t", "42", "", false},
    };

    for (const auto& testCase : cases) {
        SCOPED_TRACE(::testing::PrintToString(testCase.input));
        const auto result = bigint::strIsNum(testCase.input);
        EXPECT_EQ(result.status, Status::Valid);
        EXPECT_EQ(result.intPart, testCase.integer);
        EXPECT_EQ(result.decPart, testCase.fraction);
        EXPECT_EQ(result.negative, testCase.negative);
    }
}

TEST(StringValidation, EmptyInputIsDistinctFromInvalidInput) {
    constexpr std::array<std::string_view, 4> cases{
        "", " ", "\t", " \t \t "
    };

    for (const auto input : cases) {
        SCOPED_TRACE(::testing::PrintToString(input));
        const auto result = bigint::strIsNum(input);
        EXPECT_EQ(result.status, Status::Empty);
        EXPECT_TRUE(result.intPart.empty());
        EXPECT_TRUE(result.decPart.empty());
        EXPECT_FALSE(result.negative);
    }
}

TEST(StringValidation, MalformedTextResetsAllResultFields) {
    constexpr std::array<std::string_view, 30> cases{
        "+", "-", ".", "+.", "-.", "++1", "--1", "+-1", "-+1",
        "1.2.3", "1..", "1e3", "1E3", "1,000", "0x10", "12x", "x12",
        "1 2", "1\t2", "\n1", "1\r", "\f", "\v", "\n", "1\n2",
        "-000x", "-000.00x", "-00123.4500x", "-.00.1", "- 0"
    };

    for (const auto input : cases) {
        SCOPED_TRACE(::testing::PrintToString(input));
        const auto result = bigint::strIsNum(input);
        EXPECT_EQ(result.status, Status::Invalid);
        EXPECT_TRUE(result.intPart.empty());
        EXPECT_TRUE(result.decPart.empty());
        EXPECT_FALSE(result.negative);
    }
}

TEST(StringValidation, RejectsEmbeddedNullAndNonAsciiBytes) {
    const std::string embeddedNull{"12\0.3", 5};
    const std::string nonAscii{"1\xC2\xA0", 3};

    EXPECT_EQ(bigint::strIsNum(std::string_view{embeddedNull}).status, Status::Invalid);
    EXPECT_EQ(bigint::strIsNum(std::string_view{nonAscii}).status, Status::Invalid);
}

TEST(StringValidation, CanonicalViewsReferToTheOriginalStorage) {
    const std::string input = " \t-0012.03400 \t";
    const auto result = bigint::strIsNum(input);

    ASSERT_EQ(result.status, Status::Valid);
    EXPECT_EQ(result.intPart, "12");
    EXPECT_EQ(result.decPart, "034");
    EXPECT_EQ(result.intPart.data(), input.data() + 5);
    EXPECT_EQ(result.decPart.data(), input.data() + 8);
}

TEST(StringValidation, RespectsStringViewLengthWithoutNullTermination) {
    const std::string backing = "x-0012.7500z";
    const std::string_view slice{backing.data() + 1, 10};
    const auto result = bigint::strIsNum(slice);

    ASSERT_EQ(result.status, Status::Valid);
    EXPECT_EQ(result.intPart, "12");
    EXPECT_EQ(result.decPart, "75");
    EXPECT_TRUE(result.negative);
}
