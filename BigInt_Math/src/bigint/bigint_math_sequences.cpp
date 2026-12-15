//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Sequences mathematics implementation.

#include "bigint/bigint_math.hpp"
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace bigint {

	// Precondition: n is normalised.
	[[nodiscard]] FibonacciPair fibonacciPair(const BigInt& n) {
		if (n.isNegative()) {
			throw std::domain_error{
				"Fibonacci pair requires a nonnegative index"
			};
		}

		if (n.isZero()) {
			return {0, 1};
		}

		BigInt current = 1;
		BigInt previous = 0;

		bool oddIndex = true;

		const auto advance = [&](const bool bit) {
			const BigInt a2 = current * current;
			const BigInt b2 = previous * previous;

			// Cassini's identity:
			// F(k) * F(k-1) = F(k)^2 - F(k-1)^2 + (-1)^k
			BigInt cross = a2 - b2;

			if (oddIndex) {
				--cross;
			}
			else {
				++cross;
			}

			BigInt even = a2 + cross * 2;
			BigInt previousOdd = a2 + b2;

			if (bit) {
				// Advance to (F(2k+1), F(2k)).
				previousOdd += even;

				current.swap(previousOdd);
				previous.swap(even);
			}
			else {
				// Advance to (F(2k), F(2k-1)).
				current.swap(even);
				previous.swap(previousOdd);
			}

			oddIndex = bit;
		};

		// Native integer fast path.
		if (const auto native = n.toInt<std::uintmax_t>()) {
			auto bit = std::bit_width(*native) - 1;

			while (bit > 0) {
				--bit;
				advance(( ( *native >> bit ) & 1u ) != 0);
			}
		}
		else {
			// Arbitrary-precision index fallback.
			BigInt remaining = n;
			std::vector<bool> bits;

			while (remaining > 1) {
				bits.push_back(remaining.isOdd());
				remaining /= 2;
			}

			for (auto it = bits.rbegin(); it != bits.rend(); ++it) {
				advance(*it);
			}
		}

		return {
			std::move(current),
			std::move(previous)
		};
	}

	[[nodiscard]] BigInt fibonacci(const BigInt& n) {
		BigInt result = bigint::fibonacciPair(bigint::abs(n)).current;

		if (n.isNegative() && n.isEven()) {
			result.negate();
		}

		return result;
	}

	[[nodiscard]] BigInt lucas(const BigInt& n) {
		auto [current, previous] =
			bigint::fibonacciPair(bigint::abs(n));

		current += previous * 2;

		if (n.isNegative() && n.isOdd()) {
			current.negate();
		}

		return current;
	}

} // namespace bigint
