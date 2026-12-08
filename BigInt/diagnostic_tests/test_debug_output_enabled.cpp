//
// Created by artyk on 10/30/26.
//

#include <string>
#include <iostream>

#include <gtest/gtest.h>
#include <gtest/internal/gtest-port.h>

#include "bigint/utils.hpp"

static_assert(DEBUGMODE == 1);

TEST(UtilsTest, Cout_DebugOutEnabled) {
	testing::internal::CaptureStdout();

	// Keep the cdbg call immediately after the line-number calculation.
	const int call_line = __LINE__ + 1;
	cdbg << "Answer to life, universe, and everything: 42\n";

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	const std::string expected = std::string("[DEBUG] [") + __FILE__ + "] [" + __func__ + "()::" +
		std::to_string(call_line) + "] -> Answer to life, universe, and everything: 42\n";

	EXPECT_EQ(actual, expected);
}

TEST(UtilsTest, Cout_DebugOutEnabled_EvaluatesExpressionsOnce) {
	int evaluations = 0;
	testing::internal::CaptureStdout();

	const int call_line = __LINE__ + 1;
	cdbg << ++evaluations << NLC;

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	const std::string expected = std::string("[DEBUG] [") + __FILE__ + "] [" + __func__ + "()::" +
		std::to_string(call_line) + "] -> 1\n";

	EXPECT_EQ(evaluations, 1);
	EXPECT_EQ(actual, expected);
}

TEST(UtilsTest, Cout_DebugOutEnabled_IfElseSafety) {
	int unexpectedElse = 0;
	int expectedElse = 0;
	testing::internal::CaptureStdout();

	const int call_line = __LINE__ + 2;
	if (true)
		cdbg << "Taken" << NLC;
	else
		++unexpectedElse;

	if (false)
		cdbg << "Not taken" << NLC;
	else
		++expectedElse;

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	const std::string expected = std::string("[DEBUG] [") + __FILE__ + "] [" + __func__ + "()::" +
		std::to_string(call_line) + "] -> Taken\n";

	EXPECT_EQ(unexpectedElse, 0);
	EXPECT_EQ(expectedElse, 1);
	EXPECT_EQ(actual, expected);
}

TEST(UtilsTest, Cout_DebugOutEnabled_SharesCoutOrdering) {
	testing::internal::CaptureStdout();

	std::cout << "Before\n";
	const int call_line = __LINE__ + 1;
	cdbg << "Debug message" << NLC;
	std::cout << "After\n";

	std::cout.flush();
	const std::string actual = testing::internal::GetCapturedStdout();

	const std::string expected = std::string("Before\n[DEBUG] [") + __FILE__ + "] [" + __func__ + "()::" +
		std::to_string(call_line) + "] -> Debug message\nAfter\n";

	EXPECT_EQ(actual, expected);
}
