//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Public integer mathematics declarations and result types.
/// @details Include bigint_math.hpp for the complete API. BigInt operands must be normalised.
/// Calculations can require intermediate storage beyond the final result size.

#ifndef CSC_481_BIGINT_BIGINT_MATH_DECLARATION_HPP
#define CSC_481_BIGINT_BIGINT_MATH_DECLARATION_HPP

#include "bigint/bigint.hpp"
#include <optional>
#include <random>

namespace bigint {

	// General arithmetic
	[[nodiscard]] inline BigInt abs(const BigInt& val);
	[[nodiscard]] inline BigInt fdim(const BigInt& a, const BigInt& b);
	// Computes the exact product and then the sum; intermediate capacity may exceed the result.
	[[nodiscard]] inline BigInt fma(const BigInt& a, const BigInt& b, const BigInt& c);
	[[nodiscard]] inline BigInt copysign(BigInt a, const BigInt& b);
	[[nodiscard]] BigInt midpoint(const BigInt& a, const BigInt& b);
	// Integer parameter: floating-point arguments are converted to BigInt before evaluation.
	[[nodiscard]] BigInt lerp(const BigInt& a, const BigInt& b, const BigInt& t);

	// Powers, roots and logarithms
	[[nodiscard]] BigInt exp10(const BigInt& num);
	[[nodiscard]] BigInt pow(const BigInt& val, const BigInt& exponent);
	[[nodiscard]] std::optional<BigInt> powBounded(BigInt base, BigInt exponent, const BigInt& limit);
	[[nodiscard]] BigInt root(const BigInt& num, const BigInt& order);
	[[nodiscard]] BigInt hypot(const BigInt& a, const BigInt& b);
	[[nodiscard]] BigInt hypot(const BigInt& a, const BigInt& b, const BigInt& c);
	[[nodiscard]] BigInt log(const BigInt& num, const BigInt& base);
	[[nodiscard]] inline BigInt sqrt(const BigInt& num);
	[[nodiscard]] inline BigInt cbrt(const BigInt& num);
	[[nodiscard]] inline BigInt log10(const BigInt& num);
	[[nodiscard]] inline BigInt log2(const BigInt& num);
	[[nodiscard]] inline BigInt exp2(const BigInt& num);

	// Number-theoretic foundations
	[[nodiscard]] BigInt gcd(BigInt a, BigInt b);
	[[nodiscard]] BigInt lcm(const BigInt& a, const BigInt& b);
	struct ExtendedGcdResult {
		BigInt gcd;
		BigInt x;
		BigInt y;
	};

	[[nodiscard]] ExtendedGcdResult extendedGcd(BigInt a, BigInt b);
	[[nodiscard]] bool isCoprime(const BigInt& a, const BigInt& b);
	[[nodiscard]] int jacobi(const BigInt& num, BigInt modulus);

	// Modular arithmetic
	[[nodiscard]] BigInt mod(const BigInt& num, const BigInt& modulus);
	[[nodiscard]] BigInt addmod(const BigInt& a, const BigInt& b, const BigInt& modulus);
	[[nodiscard]] BigInt mulmod(const BigInt& a, const BigInt& b, const BigInt& modulus);
	[[nodiscard]] BigInt modInverse(const BigInt& num, const BigInt& modulus);
	[[nodiscard]] BigInt powmod(const BigInt& base, BigInt exponent, const BigInt& modulus);

	// Combinatorics
	[[nodiscard]] BigInt factorial(const BigInt& val);
	[[nodiscard]] BigInt gamma(const BigInt& val);
	[[nodiscard]] BigInt tgamma(const BigInt& num);
	[[nodiscard]] BigInt binomial(const BigInt& n, BigInt k);

	// Integer sequences
	struct FibonacciPair {
		BigInt current;
		BigInt previous;
	};

	// Requires a nonnegative index; signed indices are supported by fibonacci() and lucas().
	[[nodiscard]] FibonacciPair fibonacciPair(const BigInt& n);
	[[nodiscard]] BigInt fibonacci(const BigInt& n);
	[[nodiscard]] BigInt lucas(const BigInt& n);

	// Perfect-power predicates
	[[nodiscard]] bool isPerfectSquare(const BigInt& num);
	[[nodiscard]] bool isPerfectCube(const BigInt& num);
	[[nodiscard]] bool isPerfectPower(const BigInt& num, const BigInt& order);
	[[nodiscard]] bool isPerfectPower(const BigInt& num);

	// Binary magnitude and counting
	[[nodiscard]] bool isPowerOfTwo(const BigInt& num);
	[[nodiscard]] BigInt bitWidth(const BigInt& num);
	[[nodiscard]] BigInt bitFloor(const BigInt& num);
	[[nodiscard]] BigInt bitCeil(const BigInt& num);
	[[nodiscard]] BigInt popcount(const BigInt& num);
	[[nodiscard]] BigInt countrZero(const BigInt& num);
	[[nodiscard]] BigInt countrOne(const BigInt& num);

	// Random generation
	template <std::uniform_random_bit_generator URBG>
	[[nodiscard]] inline BigInt randomBelow(const BigInt& upperBound, URBG& generator);

} // namespace bigint

#endif // CSC_481_BIGINT_BIGINT_MATH_DECLARATION_HPP
