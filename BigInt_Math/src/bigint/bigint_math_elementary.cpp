//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Elementary mathematics implementation.

#include "bigint/bigint_math.hpp"
#include <deque>
#include <stdexcept>

namespace bigint {

	[[nodiscard]] BigInt exp10(const BigInt& num) {
		if (num.isNegative()) {
			return 0;
		}

		const auto [quotient, remainder] = num.divmod(LIMB_DIGITS);
		const auto index = quotient.toInt<std::size_t>();

		BigInt result = 0;

		if (!index || *index >= result.getMaxLimbCount()) {
			throw std::length_error{
				"Decimal exponentiation exceeds maximum limb storage capacity"
			};
		}

		const limb_t value = powersOf10[remainder.getFirstLimb()];

		if (!result.setLimb(*index, value)) {
			throw std::logic_error{
				"Invalid limb value during decimal exponentiation"
			};
		}

		return result;
	}

	[[nodiscard]] BigInt pow(const BigInt& val, const BigInt& exponent) {
		if (!val) {
			if (exponent.isNegative()) {
				throw std::domain_error{
					"Zero to the power of negative values is undefined"
				};
			}
			if (!exponent) {
				return 1;
			}
			return 0;
		}
		if (val == 1) {
			return 1;
		}
		if (val == -1) {
			if (exponent.isOdd()) {
				return -1;
			}
			return 1;
		}

		if (exponent.isNegative()) {
			return 0;
		}
		if (!exponent) {
			return 1;
		}

		if (val == 2) {
			return BigInt(1) << exponent;
		}


		BigInt x = val, y = 1;
		BigInt exp = exponent;

		while (exp > 1) {
			if (exp.isOdd()) {
				y *= x;
				exp--;
			}
			x *= x;
			exp /= 2;
		}


		return x * y;
	}

	[[nodiscard]] std::optional<BigInt> powBounded(BigInt base, BigInt exponent, const BigInt& limit) {
		if (base.isNegative() ||
			exponent.isNegative() ||
			limit.isNegative()) {
			throw std::domain_error{
				"Bounded exponentiation requires nonnegative arguments"
			};
		}

		if (exponent.isZero()) {
			if (limit.isZero()) {
				return std::nullopt;
			}
			return BigInt(1);
		}

		if (base.isZero()) {
			return BigInt(0);
		}

		if (base > limit) {
			return std::nullopt;
		}

		if (base == 1) {
			return BigInt(1);
		}

		const auto limitLimbs = limit.getLimbCount();

		// Both operands must be positive and no greater than limit.
		const auto exceedsLimit = [&](const BigInt& a, const BigInt& b) {
			if (a == 1 || b == 1) {
				return false;
			}

			const auto aLimbs = a.getLimbCount();
			const auto bLimbs = b.getLimbCount();
			const auto remainingLimbs = limitLimbs - bLimbs;

			if (aLimbs < remainingLimbs) {
				return false;
			}

			if (aLimbs - 1 > remainingLimbs) {
				return true;
			}

			return a > limit / b;
		};

		BigInt result = 1;

		while (!exponent.isZero()) {
			if (exponent.isOdd()) {
				if (exceedsLimit(result, base)) {
					return std::nullopt;
				}

				result *= base;
			}

			exponent >>= 1;

			if (exponent.isZero()) {
				break;
			}

			if (exceedsLimit(base, base)) {
				return std::nullopt;
			}

			base *= base;
		}

		return result;
	}

	[[nodiscard]] BigInt root(const BigInt& num, const BigInt& order) {
		if (order.isZero()) {
			throw std::domain_error{
				"Root of order 0 is undefined"
			};
		}

		if (num.isNegative() && order.isEven()) {
			throw std::domain_error{
				"Root of negative number of even order is undefined"
			};
		}

		if (order.isNegative()) {
			if (num.isZero()) {
				throw std::domain_error{
					"Root of zero of negative order is undefined"
				};
			}

			if (num == 1 || num == -1) {
				return num;
			}

			return 0;
		}

		if (order == 1) {
			return num;
		}

		if (num.isNegative()) {
			return -bigint::root(-num, order);
		}

		if (num.isZero() || num == 1) {
			return num;
		}

		const BigInt digits = num.getDigitCountExact();

		// Since num < 10^digits < 2^(4*digits),
		// sufficiently large root orders produce 1.
		if (order >= digits * 4) {
			return 1;
		}

		BigInt current = bigint::exp10(
			( digits - 1 ) / order + 1
		);

		const BigInt orderMinusOne = order - 1;
		const bool squareRoot = order == 2;

		while (true) {
			BigInt quotient = 0;

			if (squareRoot) {
				quotient = num / current;
			}
			else if (const auto denominator =
				bigint::powBounded(
					current, orderMinusOne, num
				)) {
				quotient = num / *denominator;
			}

			if (quotient >= current) {
				return current;
			}

			current -= ( current - quotient - 1 ) / order + 1;
		}
	}

	[[nodiscard]] BigInt hypot(const BigInt& a, const BigInt& b) {
		if (a.isZero()) {
			return bigint::abs(b);
		}
		if (b.isZero()) {
			return bigint::abs(a);
		}

		return bigint::sqrt(a * a + b * b);
	}

	[[nodiscard]] BigInt hypot(const BigInt& a, const BigInt& b, const BigInt& c) {
		if (a.isZero()) {
			return bigint::hypot(b, c);
		}
		if (b.isZero()) {
			return bigint::hypot(a, c);
		}
		if (c.isZero()) {
			return bigint::hypot(a, b);
		}

		return bigint::sqrt(a * a + b * b + c * c);
	}

	[[nodiscard]] BigInt log(const BigInt& num, const BigInt& base) {
		if (!num.isPositive() || base <= 1) {
			throw std::domain_error{
				"Logarithm requires a positive argument and a base greater than one"
			};
		}
		if (base == 10) {
			return bigint::log10(num);
		}
		if (num < base) {
			return 0;
		}

		// Build successive powers base^(2^i),
		// never exceeding num.
		std::deque<BigInt> powers;
		powers.push_back(base);
		const auto numLimbs = num.getLimbCount();

		while (true) {
			const BigInt& power = powers.back();
			const auto powerLimbs = power.getLimbCount();

			// Only divide when the limb counts cannot
			// guarantee that the square fits.
			if (powerLimbs >= numLimbs - powerLimbs &&
				power > num / power) {
				break;
			}

			powers.push_back(power * power);
		}

		// Extract exponent bits from most to least significant.
		BigInt remaining = num;
		BigInt result = 0;

		while (!powers.empty()) {
			result *= 2;

			if (remaining >= powers.back()) {
				remaining /= powers.back();
				++result;
			}

			powers.pop_back();
		}

		return result;
	}

} // namespace bigint
