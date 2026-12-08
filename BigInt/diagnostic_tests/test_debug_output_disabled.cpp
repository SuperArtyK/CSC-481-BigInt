//
// Created by artyk on 10/30/26.
//

#include <string>
#include <iostream>

#include <gtest/gtest.h>
#include <gtest/internal/gtest-port.h>

#include "bigint/utils.hpp"

static_assert(DEBUGMODE == 0);

TEST(UtilsTest, Cout_DebugOutDisabled) {
	testing::internal::CaptureStdout();

	cdbg << "Answer to life, universe, and everything: 42\n";

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	EXPECT_EQ(actual, "");
}

TEST(UtilsTest, Cout_DebugOutDisabled_DoesNotEvaluateExpressions) {
	int evaluations = 0;
	testing::internal::CaptureStdout();

	cdbg << ++evaluations << NLC;

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	EXPECT_EQ(evaluations, 0);
	EXPECT_EQ(actual, "");
}

TEST(UtilsTest, Cout_DebugOutDisabled_IfElseSafety) {
	int unexpectedElse = 0;
	int expectedElse = 0;
	testing::internal::CaptureStdout();

	if (true)
		cdbg << "Not printed" << NLC;
	else
		++unexpectedElse;

	if (false)
		cdbg << "Not printed either" << NLC;
	else
		++expectedElse;

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	EXPECT_EQ(unexpectedElse, 0);
	EXPECT_EQ(expectedElse, 1);
	EXPECT_EQ(actual, "");
}
