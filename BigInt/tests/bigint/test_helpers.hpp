//
// Created by artyk on 11/7/26.
//

#ifndef CSC_481_BIGINT_TEST_HELPERS_HPP
#define CSC_481_BIGINT_TEST_HELPERS_HPP

#include <gtest/gtest.h>
#include <compare>
#include <concepts>
#include <initializer_list>
#include <type_traits>
#include <utility>
#include <vector>
#include "bigint/bigint.hpp"

/// @brief Test support utilities for validating BigInt internals and numerical behavior.
/// @details This namespace contains helpers used by unit tests to inspect private representation details,
///          assert expected storage layouts, and confirm that assignment operations preserve the value
///          without changing internal sign or limb ordering. It also provides numerical comparison assertions.
namespace bigint_test {

	/// @brief Test helper for inspecting the private internal representation of a BigInt.
	/// @note This is intentionally a test-only bridge that exposes internals so unit tests can verify
	///       normalization, sign handling, and storage layout without relying on user-facing behavior.
	struct Inspector {

		/// @brief Returns the raw limb storage of the bigint in least-significant-first order.
		/// @param bint BigInt instance to inspect.
		/// @return Vector containing the stored magnitude limbs.
		static std::vector<limb_t> getLimbs(const BigInt& bint) {
			return {bint.m_lstDigits.begin(), bint.m_lstDigits.end()};
		}

		/// @brief Returns the sign flag stored in the bigint.
		/// @param bint BigInt instance to inspect.
		/// @return True if the value is negative, false otherwise.
		static bool getNegative(const BigInt& bint) {
			return bint.m_bNegative;
		}

		/// @brief Loads a bigint directly with a supplied internal limb list and sign.
		/// @param bint BigInt instance to populate.
		/// @param limbs Sequence of magnitude limbs in least-significant-first order.
		/// @param neg Sign flag to assign to the bigint.
		static void load(BigInt& bint, const std::initializer_list<limb_t>& limbs, const bool neg) {
			bint.m_lstDigits.assign(limbs);
			bint.m_bNegative = neg;
		}

	};

	/// @brief Asserts that a bigint matches the expected internal representation.
	/// @param value BigInt instance under test.
	/// @param expectedLimbs Expected limb sequence in least-significant-first order.
	/// @param expectedNegative Expected value of the sign flag.
	inline void expectRepresentation(
		const BigInt& value,
		const std::vector<limb_t>& expectedLimbs,
		const bool expectedNegative
	) {
		EXPECT_EQ(Inspector::getLimbs(value), expectedLimbs);
		EXPECT_EQ(Inspector::getNegative(value), expectedNegative);
	}

	/// @brief Checks all seven comparison operators in one operand order.
	/// @tparam L Left operand type.
	/// @tparam R Right operand type.
	/// @tparam Ordering Expected comparison category.
	/// @param lhs Left operand.
	/// @param rhs Right operand.
	/// @param expected Independently established ordering of lhs relative to rhs.
	template <typename L, typename R, typename Ordering>
	void expectComparisonDirection(const L& lhs, const R& rhs, const Ordering expected) {
		static_assert(std::same_as<decltype(lhs <=> rhs), Ordering>);
		static_assert(std::same_as<decltype(lhs == rhs), bool>);
		EXPECT_EQ((lhs <=> rhs), expected);
		EXPECT_EQ((lhs == rhs), expected == 0);
		EXPECT_EQ((lhs != rhs), expected != 0);
		EXPECT_EQ((lhs < rhs), expected < 0);
		EXPECT_EQ((lhs <= rhs), expected <= 0);
		EXPECT_EQ((lhs > rhs), expected > 0);
		EXPECT_EQ((lhs >= rhs), expected >= 0);
	}

	/// @brief Checks every comparison in both operand orders and verifies unchanged BigInt storage.
	/// @tparam R Right operand type.
	/// @tparam Ordering Expected comparison category.
	/// @param lhs Normalized BigInt operand.
	/// @param rhs Operand to compare against.
	/// @param expected Independently established ordering of lhs relative to rhs.
	template <typename R, typename Ordering>
	void expectComparisons(const BigInt& lhs, const R& rhs, const Ordering expected) {
		ASSERT_TRUE(lhs.isNormalised());
		const auto lhsLimbs = Inspector::getLimbs(lhs);
		const bool lhsNegative = Inspector::getNegative(lhs);

		const auto checkBothDirections = [&] {
			{
				SCOPED_TRACE("BigInt on the left");
				expectComparisonDirection(lhs, rhs, expected);
			}
			{
				SCOPED_TRACE("BigInt on the right");
				expectComparisonDirection(rhs, lhs, 0 <=> expected);
			}
		};

		if constexpr (std::same_as<std::remove_cvref_t<R>, BigInt>) {
			ASSERT_TRUE(rhs.isNormalised());
			const auto rhsLimbs = Inspector::getLimbs(rhs);
			const bool rhsNegative = Inspector::getNegative(rhs);
			checkBothDirections();
			expectRepresentation(rhs, rhsLimbs, rhsNegative);
		}
		else {
			checkBothDirections();
		}
		expectRepresentation(lhs, lhsLimbs, lhsNegative);
	}

	/// @brief Verifies that copy-assignment preserves the original internal representation.
	/// @param sourceLimbs Initial limb sequence for the source bigint.
	/// @param sourceNegative Initial sign state of the source bigint.
	inline void testCopyPreservesRepresentation(
		const std::initializer_list<limb_t>& sourceLimbs,
		const bool sourceNegative
	) {
		BigInt source;
		BigInt destination;
		Inspector::load(source, sourceLimbs, sourceNegative);

		destination = source;

		const std::vector<limb_t> expectedLimbs(sourceLimbs);
		expectRepresentation(destination, expectedLimbs, sourceNegative);
		expectRepresentation(source, expectedLimbs, sourceNegative);
	}

	/// @brief Verifies that move-assignment preserves the source state while transferring ownership.
	/// @param sourceLimbs Initial limb sequence for the source bigint.
	/// @param sourceNegative Initial sign state of the source bigint.
	inline void testMovePreservesRepresentation(
		const std::initializer_list<limb_t>& sourceLimbs,
		const bool sourceNegative
	) {
		BigInt source;
		BigInt destination;
		Inspector::load(source, sourceLimbs, sourceNegative);

		destination = std::move(source);

		expectRepresentation(destination, std::vector<limb_t>(sourceLimbs), sourceNegative);
	}

}


#endif //CSC_481_BIGINT_TEST_HELPERS_HPP
