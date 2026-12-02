//
// Created by artyk on 11/2/26.
//

#include <gtest/gtest.h>
#include "bigint/utils.hpp"

TEST(UtilsTest, NewLine) {
	EXPECT_EQ(NLC, '\n');
	EXPECT_EQ(std::string(NLS), "\n");
}

TEST(UtilsTest, Mod0) {
	EXPECT_EQ(mod0(15,5), (15%5) == 0);
	EXPECT_EQ(mod0(15,4), (15%4) == 0);
}

TEST(UtilsTest, Mod0_ExpressionArguments) {
	EXPECT_TRUE(mod0(2 + 2, 2));
	EXPECT_TRUE(mod0(12, 2 + 2));
	EXPECT_TRUE(mod0(6 + 6, 2 + 2));
	EXPECT_FALSE(mod0(7 + 2, 2 + 2));
}

TEST(UtilsTest, Mod0_SimpleVariables) {
	int dividend = 15;
	int divisor = 5;

	EXPECT_TRUE(mod0(dividend, divisor));

	divisor = 4;
	EXPECT_FALSE(mod0(dividend, divisor));
}

TEST(UtilsTest, Mod0_EvaluatesArgumentsOnce) {
	int dividendEvaluations = 0;
	int divisorEvaluations = 0;

	auto dividend = [&]() {
		++dividendEvaluations;
		return 20;
	};
	auto divisor = [&]() {
		++divisorEvaluations;
		return 5;
	};

	EXPECT_TRUE(mod0(dividend(), divisor()));
	EXPECT_EQ(dividendEvaluations, 1);
	EXPECT_EQ(divisorEvaluations, 1);
}

TEST(UtilsTest, boolToString) {
	EXPECT_EQ(bigint::boolToString(true), "true");
	EXPECT_EQ(bigint::boolToString(123), "true");
	EXPECT_EQ(bigint::boolToString(false), "false");
	EXPECT_EQ(bigint::boolToString(0), "false");
	
}
