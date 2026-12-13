//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Template definitions for caller-owned random generators.

#ifndef CSC_481_BIGINT_BIGINT_MATH_RANDOM_HPP
#define CSC_481_BIGINT_BIGINT_MATH_RANDOM_HPP

#include "bigint_math_declaration.hpp"
#include <cstddef>
#include <random>
#include <stdexcept>

namespace bigint {

	template<std::uniform_random_bit_generator URBG>
	[[nodiscard]] inline BigInt randomBelow(const BigInt& upperBound, URBG& generator) {
		if (!upperBound.isPositive()) {
			throw std::domain_error{
				"Random upper bound must be positive"
			};
		}

		if (upperBound == 1) {
			return 0;
		}

		const BigInt maxValue = upperBound - 1;

		// Native fast path.
		if (const auto native = maxValue.toInt<limb_t>()) {
			std::uniform_int_distribution<limb_t> distribution(
				0, *native
			);

			return distribution(generator);
		}

		const auto limbCount = maxValue.getLimbCount();

		std::uniform_int_distribution<limb_t> upper(
			0, maxValue.getLastLimb()
		);

		std::uniform_int_distribution<limb_t> lower(
			0, STORAGE_MAX
		);

		BigInt candidate = 0;

		while (true) {
			// Set the highest limb first to allocate storage.
			if (!candidate.setLimbRaw(
					limbCount - 1, upper(generator))) {
				throw std::logic_error{
					"Invalid random leading limb"
				};
			}

			// Generate the remaining limbs.
			for (std::size_t i = limbCount - 1; i > 0; --i) {
				if (!candidate.setLimbRaw(
						i - 1, lower(generator))) {
					throw std::logic_error{
						"Invalid random limb"
					};
				}
			}

			candidate.normalise();

			if (candidate <= maxValue) {
				return candidate;
			}
		}
	}

} // namespace bigint

#endif // CSC_481_BIGINT_BIGINT_MATH_RANDOM_HPP
