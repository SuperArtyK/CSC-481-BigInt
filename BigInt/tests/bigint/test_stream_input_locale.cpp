#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <ios>
#include <locale>
#include <sstream>
#include <string>
#include "bigint/bigint.hpp"
#include "test_helpers.hpp"

namespace {
    // Treat ASCII space and tab as ordinary token characters, while retaining
    // classic classification for all other characters.
    class SpaceTabTokenFacet : public std::ctype<char> {
        static const mask* tokenTable() {
            static const auto table = [] {
                std::array<mask, table_size> result{};
                std::copy_n(classic_table(), table_size, result.begin());
                for (const char c : {' ', '\t'}) {
                    result[static_cast<unsigned char>(c)] &= static_cast<mask>(~space);
                }
                return result;
            }();
            return table.data();
        }
    public:
        SpaceTabTokenFacet() : std::ctype<char>(tokenTable()) {}
    };
}

TEST(BigintStreamInput, LocaleSpaceTabOnlyTokenIsNotNumeric) {
    const std::locale locale(std::locale::classic(), new SpaceTabTokenFacet);
    for (const bool throwOnFailure : {false, true}) {
        std::istringstream stream(" \t \n42");
        stream.imbue(locale);
        BigInt value;
        bigint_test::Inspector::load(value, {123, 0}, true);
        if (throwOnFailure) {
            stream.exceptions(std::ios::failbit);
            EXPECT_THROW(stream >> value, std::ios_base::failure);
        } else {
            EXPECT_EQ(&(stream >> value), &stream);
        }
        EXPECT_TRUE(stream.fail());
        EXPECT_FALSE(stream.bad());
        bigint_test::expectRepresentation(value, {123, 0}, true);
        stream.clear();
        stream >> value;
        ASSERT_FALSE(stream.fail());
        ASSERT_TRUE(value.isNormalised());
        bigint_test::expectRepresentation(value, {42}, false);
    }
}

TEST(BigintStreamInput, LocaleTokenWithBoundarySpaceTabAndDigitsIsAccepted) {
    std::istringstream stream(" \t-42.9 \t");
    stream.imbue(std::locale(std::locale::classic(), new SpaceTabTokenFacet));
    BigInt value(7);
    stream >> value;
    ASSERT_FALSE(stream.fail());
    ASSERT_TRUE(value.isNormalised());
    bigint_test::expectRepresentation(value, {42}, true);
}
