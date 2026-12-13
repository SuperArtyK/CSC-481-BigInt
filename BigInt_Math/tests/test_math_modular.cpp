#include <gtest/gtest.h>
#include <numeric>
#include <stdexcept>
#include "bigint/bigint_math.hpp"

namespace {
int residue(int n, int m) {
    return (n % m + m) % m;
}
} // namespace

TEST(BigIntMathModular, SmallSignedResidues) {
    for (int m = 1; m <= 9; ++m) {
        for (int a = -8; a <= 8; ++a) {
            SCOPED_TRACE(m);
            SCOPED_TRACE(a);
            EXPECT_EQ(bigint::mod(a, m), residue(a, m));
            for (int b = -8; b <= 8; ++b) {
                SCOPED_TRACE(b);
                EXPECT_EQ(bigint::addmod(a, b, m), residue(a + b, m));
                EXPECT_EQ(bigint::mulmod(a, b, m), residue(a * b, m));
            }
        }
    }
}

TEST(BigIntMathModular, InverseAndPowers) {
    for (int m = 2; m <= 12; ++m) {
        for (int a = -8; a <= 8; ++a) {
            SCOPED_TRACE(m);
            SCOPED_TRACE(a);
            int expected = 1;
            for (int e = 0; e <= 7; ++e) {
                SCOPED_TRACE(e);
                EXPECT_EQ(bigint::powmod(a, e, m), expected);
                expected = residue(expected * a, m);
            }
            if (std::gcd(a, m) == 1) {
                int inverse = 1;
                while (residue(a * inverse, m) != 1) {
                    ++inverse;
                }
                EXPECT_EQ(bigint::modInverse(a, m), inverse);
                EXPECT_EQ(bigint::powmod(a, -1, m), inverse);
                EXPECT_EQ(bigint::powmod(a, -3, m), residue(inverse * inverse * inverse, m));
            } else {
                EXPECT_THROW((void)bigint::modInverse(a, m), std::domain_error);
                EXPECT_THROW((void)bigint::powmod(a, -1, m), std::domain_error);
            }
        }
    }
    EXPECT_EQ(bigint::powmod(0, 0, 7), 1);
    EXPECT_EQ(bigint::modInverse(0, 1), 0);
    EXPECT_EQ(bigint::powmod(0, -1, 1), 0);
    EXPECT_EQ(bigint::powmod(0, 0, 1), 0);
}

TEST(BigIntMathModular, InvalidModuli) {
    for (int m : {0, -1, -7}) {
        EXPECT_THROW((void)bigint::mod(1, m), std::domain_error);
        EXPECT_THROW((void)bigint::addmod(1, 2, m), std::domain_error);
        EXPECT_THROW((void)bigint::mulmod(1, 2, m), std::domain_error);
        EXPECT_THROW((void)bigint::modInverse(1, m), std::domain_error);
        EXPECT_THROW((void)bigint::powmod(1, 0, m), std::domain_error);
    }
}

TEST(BigIntMathModular, MultiLimbReferenceValues) {
    const BigInt a("123456789012345678901234567890");
    const BigInt b("98765432109876543210987654321");
    const BigInt p("170141183460469231731687303715884105727");
    EXPECT_EQ(bigint::mod(-a, p), p - a);
    EXPECT_EQ(bigint::addmod(p - 1, p - 1, p), p - 2);
    EXPECT_EQ(bigint::mulmod(-a, b, p), BigInt("87597163105108903214924962108735381649"));
    EXPECT_EQ(bigint::modInverse(a, p), BigInt("48464825753085841100438376607502766223"));
    EXPECT_EQ(bigint::powmod(a, -123, p), BigInt("45974522661689124852796867021549648187"));
    const BigInt exponent("123456789012345678901");
    EXPECT_EQ(bigint::powmod(-a, exponent, p), BigInt("11552089647731022866561520264999929560"));
    // The middle 18-bit exponent chunk is zero: it must still advance the base.
    const BigInt sparseExponent("68719476737"); // 2^36 + 1.
    EXPECT_EQ(bigint::powmod(3, sparseExponent, 101), 93);
}
