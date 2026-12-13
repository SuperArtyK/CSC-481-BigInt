//
// Created by artyk on 12/10/26.
//

#ifndef CSC_481_BIGINT_BIGINT_MATH_HPP
#define CSC_481_BIGINT_BIGINT_MATH_HPP

#include "bigint/bigint.hpp"
#include <stdexcept>
#include <bit>
#include <cstdint>
#include <utility>
#include <vector>
#include <optional>
#include <array>
#include <cstddef>
#include <algorithm>
#include <vector>
#include <type_traits>
#include <random>

namespace bigint {
	namespace detail {
		template <std::size_t Modulus, unsigned int Order>
		consteval auto makePowerResidueTable() {
			static_assert(Modulus >= 2);
			static_assert(Modulus <= ( limb_t{1} << 32 ));
			static_assert(STORAGE_MASK % Modulus == 0);
			static_assert(Order >= 2);

			std::array<bool, Modulus> table{};

			for (limb_t base = 0; base < Modulus; ++base) {
				limb_t residue = 1;

				for (unsigned int i = 0; i < Order; ++i) {
					residue = ( residue * base ) % Modulus;
				}

				table[residue] = true;
			}

			return table;
		}

		template <unsigned int Order>
		[[nodiscard]] inline bool hasPowerResidue(const BigInt& num) {
			static constexpr auto residues256 = makePowerResidueTable<256, Order>();

			static constexpr auto residues100 = makePowerResidueTable<100, Order>();

			const limb_t low = num.getFirstLimb();

			return residues256[low % 256] && residues100[low % 100];
		}


		// Preconditions:
		// modulus > 0
		// 0 <= a < modulus
		// 0 <= b < modulus
		[[nodiscard]] inline BigInt addmodReduced(
			const BigInt& a,
			const BigInt& b,
			const BigInt& modulus
		) {
			const BigInt gap = modulus - b;

			if (a >= gap) {
				return a - gap;
			}

			return a + b;
		}


		// Preconditions:
		// modulus > 0
		// 0 <= a < modulus
		// 0 <= b < modulus
		[[nodiscard]] inline BigInt mulmodReduced(const BigInt& a, const BigInt& b, const BigInt& modulus
		) {
			if (a.isZero() || b.isZero()) {
				return 0;
			}

			if (a == 1) {
				return b;
			}
			if (b == 1) {
				return a;
			}

			const auto maxProductLimbs = std::min(
				a.getMaxLimbCount(),
				std::vector<limb_t>{}.max_size()
			);

			const auto aLimbs = a.getLimbCount();
			const auto bLimbs = b.getLimbCount();

			// Prefer ordinary multiplication when its workspace fits.
			if (aLimbs <= maxProductLimbs &&
				bLimbs <= maxProductLimbs - aLimbs) {
				return ( a * b ) % modulus;
			}

			// Mutable copies are needed only for the fallback.
			BigInt left = a;
			BigInt right = b;

			if (left < right) {
				left.swap(right);
			}

			BigInt result = 0;

			while (!right.isZero()) {
				if (right.isOdd()) {
					result = detail::addmodReduced(
						result, left, modulus
					);
				}

				right >>= 1;

				if (!right.isZero()) {
					left = detail::addmodReduced(
						left, left, modulus
					);
				}
			}

			return result;
		}

		// Preconditions:
		// magnitude is normalised and nonzero.
		template <limb_t Prime>
		[[nodiscard]] inline BigInt powerMultiplicity(BigInt magnitude) {
			static_assert(Prime == 2 || Prime == 5);

			if (magnitude.isNegative()) {
				magnitude.negate();
			}

			BigInt multiplicity = 0;

			while (magnitude.getFirstLimb() % Prime == 0) {
				if constexpr (Prime == 2) {
					constexpr auto chunkBits =
						std::countr_zero(STORAGE_MASK);

					const auto bits = std::min(
						std::countr_zero(magnitude.getFirstLimb()),
						chunkBits
					);

					magnitude >>= bits;
					multiplicity += bits;
				}
				else {
					limb_t low = magnitude.getFirstLimb();
					limb_t divisor = 1;
					std::size_t count = 0;

					while (count < LIMB_DIGITS &&
						low % Prime == 0) {
						low /= Prime;
						divisor *= Prime;
						++count;
					}

					magnitude /= divisor;
					multiplicity += count;
				}
			}

			return multiplicity;
		}

		template <typename Integer>
		[[nodiscard]] inline bool isPrimeOrder(const Integer& order) {
			if (order < 2) {
				return false;
			}

			if (order % 2 == 0) {
				return order == 2;
			}

			for (Integer divisor = 3;
			     divisor <= order / divisor;
			     divisor += 2) {
				if (order % divisor == 0) {
					return false;
				}
			}

			return true;
		}

		// Preconditions: n is normalised and nonnegative.
		// n! >= 10^S, where S = sum(n - 10^j + 1) over 10^j <= n.
		// Reject only when this lower bound proves that n! cannot fit.
		[[nodiscard]] inline bool factorialExceedsCapacity(
			const BigInt& n, const std::size_t maxLimbs
		) {
			if (maxLimbs == 0) {
				return true;
			}
			if (n < 10) {
				return false;
			}

			BigInt remainingDigits = maxLimbs;
			remainingDigits *= LIMB_DIGITS;

			// Do not construct a power of ten larger than n.
			const BigInt lastPower = n / 10;
			for (BigInt power = 10; power <= n;) {
				const BigInt contribution = n - power + 1;
				if (contribution >= remainingDigits) {
					return true;
				}
				remainingDigits -= contribution;

				if (power > lastPower) {
					break;
				}
				power *= 10;
			}

			return false;
		}
	}


	[[nodiscard]] inline BigInt exp10(const BigInt& num) {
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

	inline BigInt pow(const BigInt& val, const BigInt& exponent) {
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

	[[nodiscard]] inline std::optional<BigInt> powBounded(BigInt base, BigInt exponent, const BigInt& limit) {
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

	inline BigInt abs(const BigInt& val) {
		if (val.isNegative()) {
			return -val;
		}
		return val;
	}


	inline BigInt factorial(const BigInt& val) {
		if (val.isNegative()) {
			throw std::domain_error{
				"Factorial of negative values is undefined"
			};
		}
		BigInt result = 1;
		if (detail::factorialExceedsCapacity(val, result.getMaxLimbCount())) {
			throw std::length_error{
				"Factorial exceeds maximum limb storage capacity"
			};
		}

		if (const auto native = val.toInt<std::size_t>()) {
			for (std::size_t i = *native; i > 1; --i) {
				result *= i;
			}
		}
		else {
			// No arbitrary native-width restriction on the argument.
			for (BigInt i = val; i > 1; --i) {
				result *= i;
			}
		}
		return result;
	}

	inline BigInt gamma(const BigInt& val) {
		if (!val.isPositive()) {
			throw std::domain_error{
				"Gamma of 0 or negative values is undefined"
			};
		}
		return factorial(val - 1);
	}

	[[nodiscard]] inline BigInt root(const BigInt& num, const BigInt& order) {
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

	[[nodiscard]] inline BigInt sqrt(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Square root of negative values is undefined"
			};
		}

		return bigint::root(num, 2);
	}

	[[nodiscard]] inline BigInt cbrt(const BigInt& num) {
		return bigint::root(num, 3);
	}

	[[nodiscard]] inline BigInt log10(const BigInt& num) {
		if (num.isNegative() || num.isZero()) {
			throw std::domain_error(
				"Logarithm requires a positive argument"
			);
		}

		return num.getDigitCountExact() - 1;
	}

	[[nodiscard]] inline BigInt gcd(BigInt a, BigInt b) {
		while (!b.isZero()) {
			BigInt rem = a % b;
			a = std::move(b);
			b = std::move(rem);
		}

		if (a.isNegative()) {
			a.negate();
		}

		return a;
	}

	[[nodiscard]] inline BigInt lcm(const BigInt& a, const BigInt& b) {
		if (a.isZero() || b.isZero()) {
			return 0;
		}

		return bigint::abs(
			( a / bigint::gcd(a, b) ) * b
		);
	}

	[[nodiscard]] inline BigInt log(const BigInt& num, const BigInt& base) {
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

	[[nodiscard]] inline BigInt log2(const BigInt& num) {
		return bigint::log(num, 2);
	}

	[[nodiscard]] inline BigInt mod(const BigInt& num, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		BigInt result = num % modulus;

		if (result.isNegative()) {
			result += modulus;
		}

		return result;
	}

	[[nodiscard]] inline BigInt addmod(const BigInt& a, const BigInt& b, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		return detail::addmodReduced(
			bigint::mod(a, modulus),
			bigint::mod(b, modulus),
			modulus
		);
	}

	[[nodiscard]] inline BigInt fdim(const BigInt& a, const BigInt& b) {
		if (a <= b) {
			return 0;
		}

		return a - b;
	}

	[[nodiscard]] inline BigInt fma(const BigInt& a, const BigInt& b, const BigInt& c) {
		return a * b + c;
	}

	[[nodiscard]] inline BigInt copysign(BigInt a, const BigInt& b) {
		if (a.isNegative() != b.isNegative()) {
			a.negate();
		}

		return a;
	}

	[[nodiscard]] inline BigInt exp2(const BigInt& num) {
		if (num.isNegative()) {
			return 0;
		}

		return BigInt(1) << num;
	}

	struct ExtendedGcdResult {
		BigInt gcd;
		BigInt x;
		BigInt y;
	};

	[[nodiscard]] inline ExtendedGcdResult extendedGcd(BigInt a, BigInt b) {
		if (a.isZero() && b.isZero()) {
			return {0, 0, 0};
		}

		const bool negativeA = a.isNegative();
		const bool negativeB = b.isNegative();

		if (negativeA) {
			a.negate();
		}
		if (negativeB) {
			b.negate();
		}

		BigInt x0 = 1, x1 = 0;
		BigInt y0 = 0, y1 = 1;

		while (!b.isZero()) {
			auto [quotient, remainder] = a.divmod(b);

			// The current b already contains the GCD.
			// Avoid calculating coefficients for a zero remainder.
			if (remainder.isZero()) {
				a.swap(b);
				x0.swap(x1);
				y0.swap(y1);
				break;
			}

			a.swap(b);
			b.swap(remainder);

			x0 -= quotient * x1;
			x0.swap(x1);

			y0 -= quotient * y1;
			y0.swap(y1);
		}

		if (negativeA) {
			x0.negate();
		}
		if (negativeB) {
			y0.negate();
		}

		return {
			std::move(a),
			std::move(x0),
			std::move(y0)
		};
	}

	struct FibonacciPair {
		BigInt current;
		BigInt previous;
	};

	// Precondition: n is normalised.
	[[nodiscard]] inline FibonacciPair fibonacciPair(const BigInt& n) {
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

	[[nodiscard]] inline BigInt fibonacci(const BigInt& n) {
		BigInt result = bigint::fibonacciPair(bigint::abs(n)).current;

		if (n.isNegative() && n.isEven()) {
			result.negate();
		}

		return result;
	}

	[[nodiscard]] inline BigInt lucas(const BigInt& n) {
		auto [current, previous] =
			bigint::fibonacciPair(bigint::abs(n));

		current += previous * 2;

		if (n.isNegative() && n.isOdd()) {
			current.negate();
		}

		return current;
	}


	[[nodiscard]] inline bool isPowerOfTwo(const BigInt& num) {
		if (!num.isPositive()) {
			return false;
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::has_single_bit(*native);
		}

		constexpr auto chunkBits = std::countr_zero(STORAGE_MASK);
		constexpr limb_t chunkBase = limb_t{1} << chunkBits;

		BigInt remaining = num;

		while (true) {
			if (remaining.getFirstLimb() % chunkBase != 0) {
				return false;
			}

			remaining >>= chunkBits;

			if (const auto native = remaining.toInt<std::uintmax_t>()) {
				return std::has_single_bit(*native);
			}
		}
	}

	[[nodiscard]] inline bool isCoprime(const BigInt& a, const BigInt& b) {
		return bigint::gcd(a, b) == 1;
	}

	[[nodiscard]] inline BigInt hypot(const BigInt& a, const BigInt& b) {
		if (a.isZero()) {
			return bigint::abs(b);
		}
		if (b.isZero()) {
			return bigint::abs(a);
		}

		return bigint::sqrt(a * a + b * b);
	}

	[[nodiscard]] inline BigInt hypot(const BigInt& a, const BigInt& b, const BigInt& c) {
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

	[[nodiscard]] inline bool isPerfectSquare(const BigInt& num) {
		if (num.isNegative()) {
			return false;
		}

		if (num.isZero() || num == 1) {
			return true;
		}

		if (!detail::hasPowerResidue<2>(num)) {
			return false;
		}

		const BigInt candidate = bigint::sqrt(num);

		return candidate * candidate == num;
	}

	[[nodiscard]] inline bool isPerfectCube(const BigInt& num) {
		if (num.isZero() || num == 1 || num == -1) {
			return true;
		}

		if (!detail::hasPowerResidue<3>(num)) {
			return false;
		}

		const BigInt candidate = bigint::cbrt(num);

		return candidate * candidate * candidate == num;
	}

	[[nodiscard]] inline bool isPerfectPower(const BigInt& num, const BigInt& order) {
		if (order <= 1) {
			throw std::domain_error{
				"Perfect power detection requires an order of at least two"
			};
		}

		if (num.isNegative() && order.isEven()) {
			return false;
		}

		if (order == 2) {
			return bigint::isPerfectSquare(num);
		}

		if (order == 3) {
			return bigint::isPerfectCube(num);
		}

		if (num.isZero() || num == 1 || num == -1) {
			return true;
		}

		// A nontrivial perfect power must have a base
		// magnitude of at least two.
		if (order >= num.getDigitCountExact() * 4) {
			return false;
		}

		const BigInt magnitude = bigint::abs(num);
		const BigInt candidate = bigint::root(magnitude, order);

		if (candidate == 1) {
			return false;
		}

		const auto power = bigint::powBounded(candidate, order, magnitude);

		return power.has_value() && *power == magnitude;
	}

	[[nodiscard]] inline bool isPerfectPower(const BigInt& num) {
		if (num.isZero() || num == 1 || num == -1) {
			return true;
		}

		const bool negative = num.isNegative();

		// Test only distinct prime divisors of a known
		// prime-factor multiplicity.
		const auto testMultiplicity = [&](auto remaining) {
			using Integer = decltype(remaining);

			if (remaining % 2 == 0) {
				if (!negative && bigint::isPerfectSquare(num)) {
					return true;
				}

				do {
					remaining /= 2;
				}
				while (remaining % 2 == 0);
			}

			for (Integer divisor = 3;
			     divisor <= remaining / divisor;
			     divisor += 2) {
				if (remaining % divisor == 0) {
					if (bigint::isPerfectPower(num, divisor)) {
						return true;
					}

					do {
						remaining /= divisor;
					}
					while (remaining % divisor == 0);
				}
			}

			return remaining > 1 &&
				bigint::isPerfectPower(num, remaining);
		};

		const limb_t low = num.getFirstLimb();

		// Exploit prime factors of the storage radix.
		if (low % 2 == 0 || low % 5 == 0) {
			const BigInt multiplicity = low % 2 == 0
				                            ? detail::powerMultiplicity<2>(num)
				                            : detail::powerMultiplicity<5>(num);

			if (const auto native =
				multiplicity.toInt<std::uintmax_t>()) {
				return testMultiplicity(*native);
			}

			return testMultiplicity(multiplicity);
		}

		// Calculate a conservative binary logarithm bound
		// directly from the magnitude limbs.
		BigInt maxOrder = num.getLimbCount() - 1;

		maxOrder *= std::bit_width(STORAGE_MAX);
		maxOrder += std::bit_width(num.getLastLimb()) - 1;

		// No known prime multiplicity: enumerate prime orders.
		const auto testOrders = [&](const auto& limit) {
			using Integer = std::remove_cvref_t<decltype(limit)>;

			if (!negative && limit >= 2 &&
				bigint::isPerfectSquare(num)) {
				return true;
			}

			for (Integer order = 3; order <= limit;) {
				if (detail::isPrimeOrder(order) &&
					bigint::isPerfectPower(num, order)) {
					return true;
				}

				// Prevent native counter overflow.
				if (limit - order < 2) {
					break;
				}

				order += 2;
			}

			return false;
		};

		if (const auto native =
			maxOrder.toInt<std::uintmax_t>()) {
			return testOrders(*native);
		}

		return testOrders(maxOrder);
	}


	[[nodiscard]] inline BigInt binomial(const BigInt& n, BigInt k) {
		if (n.isNegative() || k.isNegative()) {
			throw std::domain_error{
				"Binomial coefficients require nonnegative arguments"
			};
		}

		if (k > n) {
			return 0;
		}

		BigInt numerator = n - k;

		// Apply symmetry while preserving numerator = n - k.
		if (k > numerator) {
			k.swap(numerator);
		}

		if (k.isZero()) {
			return 1;
		}

		// First recurrence term has denominator 1.
		++numerator;
		BigInt result = numerator;

		for (BigInt i = 2; i <= k; ++i) {
			++numerator;

			const BigInt common = bigint::gcd(numerator, i);

			if (common == 1) {
				result /= i;
				result *= numerator;
			}
			else {
				const BigInt denominator = i / common;

				if (denominator != 1) {
					result /= denominator;
				}

				result *= numerator / common;
			}
		}

		return result;
	}

	[[nodiscard]] inline BigInt mulmod(const BigInt& a, const BigInt& b, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		return detail::mulmodReduced(
			bigint::mod(a, modulus),
			bigint::mod(b, modulus),
			modulus
		);
	}


	[[nodiscard]] inline BigInt modInverse(const BigInt& num, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		const auto result = bigint::extendedGcd(
			bigint::mod(num, modulus),
			modulus
		);

		if (result.gcd != 1) {
			throw std::domain_error{
				"Modular inverse does not exist"
			};
		}

		return bigint::mod(result.x, modulus);
	}

	[[nodiscard]] inline BigInt powmod(const BigInt& base, BigInt exponent, const BigInt& modulus) {
		if (!modulus.isPositive()) {
			throw std::domain_error{
				"Modulus must be positive"
			};
		}

		if (modulus == 1) {
			return 0;
		}

		if (exponent.isZero()) {
			return 1;
		}

		BigInt current;

		if (exponent.isNegative()) {
			current = bigint::modInverse(base, modulus);
			exponent.negate();
		}
		else {
			current = bigint::mod(base, modulus);
		}

		if (current.isZero() || current == 1) {
			return current;
		}

		constexpr auto chunkBits =
			std::countr_zero(STORAGE_MASK);

		constexpr limb_t chunkMask =
			( limb_t{1} << chunkBits ) - 1;

		static_assert(chunkBits > 0);

		BigInt result = 1;

		while (!exponent.isZero()) {
			limb_t bits =
				exponent.getFirstLimb() & chunkMask;

			exponent >>= chunkBits;

			const auto bitsToProcess = exponent.isZero()
				                           ? std::bit_width(bits)
				                           : chunkBits;

			for (int i = 0; i < bitsToProcess; ++i) {
				if (bits & limb_t{1}) {
					result = detail::mulmodReduced(
						result, current, modulus
					);
				}

				bits >>= 1;

				// Do not square after the final exponent bit.
				if (i + 1 < bitsToProcess ||
					!exponent.isZero()) {
					current = detail::mulmodReduced(
						current, current, modulus
					);
				}
			}
		}

		return result;
	}

	[[nodiscard]] inline int jacobi(const BigInt& num, BigInt modulus) {
		if (!modulus.isPositive() || modulus.isEven()) {
			throw std::domain_error{
				"Jacobi symbol requires a positive odd modulus"
			};
		}

		BigInt numerator = bigint::mod(num, modulus);

		int sign = 1;

		constexpr auto chunkBits =
			std::countr_zero(STORAGE_MASK);

		static_assert(chunkBits >= 3);

		while (!numerator.isZero()) {
			const limb_t residue8 =
				modulus.getFirstLimb() % 8;

			const bool flipForTwo =
				residue8 == 3 || residue8 == 5;

			// Remove factors of two in safe binary chunks.
			while (numerator.isEven()) {
				const auto bits = std::min(
					std::countr_zero(numerator.getFirstLimb()),
					chunkBits
				);

				numerator >>= bits;

				if (flipForTwo && bits % 2 != 0) {
					sign = -sign;
				}
			}

			// Apply quadratic reciprocity.
			if (numerator.getFirstLimb() % 4 == 3 &&
				modulus.getFirstLimb() % 4 == 3) {
				sign = -sign;
			}

			numerator.swap(modulus);
			numerator %= modulus;
		}

		return modulus == 1 ? sign : 0;
	}
	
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
	
	[[nodiscard]] inline BigInt midpoint( const BigInt& a, const BigInt& b) {
		const bool negativeA = a.isNegative();

		if (negativeA == b.isNegative()) {
			return a + (b - a) / 2;
		}

		const BigInt sum = a + b;
		BigInt result = sum / 2;

		// Correct truncation if it rounded away from a.
		if (sum.isOdd() &&
			sum.isNegative() == negativeA) {
			if (negativeA) {
				--result;
			}
			else {
				++result;
			}
			}

		return result;
	}
	
	[[nodiscard]] inline BigInt lerp(
	const BigInt& a,
	const BigInt& b,
	const BigInt& t
) {
		if (t.isZero() || a == b) {
			return a;
		}

		if (t == 1) {
			return b;
		}

		// Extrapolate from the nearer endpoint.
		if (t > 1) {
			return b + (b - a) * (t - 1);
		}

		return a + (b - a) * t;
	}
	
	
	[[nodiscard]] inline BigInt tgamma(const BigInt& num) {
		return bigint::gamma(num);
	}
	
	[[nodiscard]] inline BigInt bitWidth(
	const BigInt& num
) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Binary width requires a nonnegative argument"
			};
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::bit_width(*native);
		}

		constexpr auto radixBits =
			std::bit_width(STORAGE_MASK) - 1;

		static_assert(radixBits > 0);

		BigInt remaining = num;
		BigInt width = 0;

		while (true) {
			// Derive a lower bound on the binary exponent.
			BigInt shift = remaining.getLimbCount() - 1;

			shift *= radixBits;
			shift += std::bit_width(
				remaining.getLastLimb()
			) - 1;

			remaining >>= shift;
			width += shift;

			if (const auto native =
					remaining.toInt<std::uintmax_t>()) {
				width += std::bit_width(*native);
				return width;
					}
		}
	}
	
	[[nodiscard]] inline BigInt bitFloor(
	const BigInt& num
) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Binary floor requires a nonnegative argument"
			};
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::bit_floor(*native);
		}

		return BigInt(1) << (bigint::bitWidth(num) - 1);
	}
	
	[[nodiscard]] inline BigInt bitCeil(
	const BigInt& num
) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Binary ceiling requires a nonnegative argument"
			};
		}

		if (num.isZero()) {
			return 1;
		}

		BigInt result = bigint::bitFloor(num);

		if (result != num) {
			result <<= 1;
		}

		return result;
	}
	
	[[nodiscard]] inline BigInt popcount(const BigInt& num) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Population count requires a nonnegative argument"
			};
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::popcount(*native);
		}

		constexpr auto chunkBits =
			std::countr_zero(STORAGE_MASK);

		constexpr limb_t chunkMask =
			(limb_t{1} << chunkBits) - 1;

		static_assert(chunkBits > 0);

		BigInt remaining = num;
		BigInt count = 0;

		while (true) {
			const limb_t bits =
				remaining.getFirstLimb() & chunkMask;

			count += std::popcount(bits);

			remaining >>= chunkBits;

			if (const auto native =
					remaining.toInt<std::uintmax_t>()) {
				count += std::popcount(*native);
				return count;
					}
		}
	}
	
	[[nodiscard]] inline BigInt countrZero(
	const BigInt& num
) {
		if (!num.isPositive()) {
			throw std::domain_error{
				"Trailing zero count requires a positive argument"
			};
		}

		if (num.isOdd()) {
			return 0;
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::countr_zero(*native);
		}

		return detail::powerMultiplicity<2>(num);
	}
	
	[[nodiscard]] inline BigInt countrOne(
	const BigInt& num
) {
		if (num.isNegative()) {
			throw std::domain_error{
				"Trailing one count requires a nonnegative argument"
			};
		}

		if (num.isEven()) {
			return 0;
		}

		if (const auto native = num.toInt<std::uintmax_t>()) {
			return std::countr_one(*native);
		}

		constexpr auto chunkBits =
			std::countr_zero(STORAGE_MASK);

		constexpr limb_t chunkMask =
			(limb_t{1} << chunkBits) - 1;

		static_assert(chunkBits > 0);

		BigInt remaining = num;
		BigInt count = 0;

		while (true) {
			const limb_t bits =
				remaining.getFirstLimb() & chunkMask;

			const auto ones = std::countr_one(bits);

			count += ones;

			if (ones < chunkBits) {
				return count;
			}

			remaining >>= chunkBits;

			if (const auto native =
					remaining.toInt<std::uintmax_t>()) {
				count += std::countr_one(*native);
				return count;
					}
		}
	}
	
}
	

#endif //CSC_481_BIGINT_BIGINT_MATH_HPP
