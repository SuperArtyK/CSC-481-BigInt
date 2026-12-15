//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Public integer mathematics declarations and result types.
/// @details Include @c bigint/bigint_math.hpp for the complete API.
/// All BigInt operands must be normalised. These functions operate on integers;
/// nonintegral mathematical results are truncated toward zero unless otherwise documented.
/// Implicit conversion from native floating-point arguments takes place before evaluation.
/// Calculations can require intermediate storage beyond the final result size.
/// Underlying arithmetic, container and allocation exceptions may propagate.
/// @see bigint_math.hpp
/// @see BigInt

#ifndef CSC_481_BIGINT_BIGINT_MATH_DECLARATION_HPP
#define CSC_481_BIGINT_BIGINT_MATH_DECLARATION_HPP

#include "bigint/bigint.hpp"
#include <optional>
#include <random>

namespace bigint {

	// General arithmetic
	/// @brief Returns the absolute value of an integer.
	/// @param val Integer whose magnitude is requested.
	/// @pre All BigInt operands are normalised.
	/// @return The nonnegative magnitude of val.
	[[nodiscard]] inline BigInt abs(const BigInt& val);

	/// @brief Calculates the positive difference of two integers.
	/// @param a First operand.
	/// @param b Second operand.
	/// @pre All BigInt operands are normalised.
	/// @return a - b when a > b; otherwise zero.
	[[nodiscard]] inline BigInt fdim(const BigInt& a, const BigInt& b);

	/// @brief Calculates an integer multiply-add.
	/// @param a First factor.
	/// @param b Second factor.
	/// @param c Addend.
	/// @pre All BigInt operands are normalised.
	/// @return The exact integer value a * b + c.
	/// @note Multiplication and addition are separate operations. The product may require more storage than the final result.
	[[nodiscard]] inline BigInt fma(const BigInt& a, const BigInt& b, const BigInt& c);

	/// @brief Returns the magnitude of a with the sign of b.
	/// @param a Magnitude operand.
	/// @param b Sign operand.
	/// @pre All BigInt operands are normalised.
	/// @return The magnitude of a with the sign of b; a zero magnitude produces canonical zero.
	/// @note Zero as a sign operand is nonnegative.
	[[nodiscard]] inline BigInt copysign(BigInt a, const BigInt& b);

	/// @brief Calculates the integer midpoint between two values.
	/// @param a First endpoint and direction of rounding.
	/// @param b Second endpoint.
	/// @pre All BigInt operands are normalised.
	/// @return The exact average rounded toward a when the average is not an integer.
	/// @note The numerical intermediates do not exceed the maximum operand magnitude.
	[[nodiscard]] BigInt midpoint(const BigInt& a, const BigInt& b);

	/// @brief Evaluates linear interpolation or extrapolation with an integer parameter.
	/// @param a Value at t = 0.
	/// @param b Value at t = 1.
	/// @param t Integer interpolation parameter.
	/// @pre All BigInt operands are normalised.
	/// @return The exact integer value a + t * (b - a).
	/// @note Integer t selects an endpoint or extrapolates; there are no integer parameters strictly between zero and one.
	/// @warning Implicit conversion of floating-point arguments to BigInt truncates them before evaluation.
	/// Intermediate values may exceed final result capacity.
	[[nodiscard]] BigInt lerp(const BigInt& a, const BigInt& b, const BigInt& t);

	// Powers, roots and logarithms
	/// @brief Calculates ten raised to an integer power.
	/// @param num Exponent.
	/// @pre All BigInt operands are normalised.
	/// @return 10 raised to num for nonnegative num; zero for negative num.
	/// @throws std::length_error If the required limb index exceeds storage capacity.
	/// @throws std::logic_error If an internal limb write unexpectedly rejects the computed limb.
	/// @see pow()
	[[nodiscard]] BigInt exp10(const BigInt& num);

	/// @brief Calculates an integer power, truncating toward zero if necessary.
	/// @param val Base.
	/// @param exponent Integer exponent.
	/// @pre All BigInt operands are normalised.
	/// @return The integer part of val raised to exponent.
	/// @throws std::domain_error If val is zero and exponent is negative.
	/// @note Zero to the power zero is one. Negative exponents return zero for base magnitudes greater than one; bases 1 and -1 retain their exact values.
	[[nodiscard]] BigInt pow(const BigInt& val, const BigInt& exponent);

	/// @brief Calculates a nonnegative integer power only if it does not exceed a limit.
	/// @param base Nonnegative base.
	/// @param exponent Nonnegative exponent.
	/// @param limit Inclusive nonnegative upper bound.
	/// @pre All BigInt operands are normalised.
	/// @return The exact power if it is at most limit; std::nullopt otherwise.
	/// @throws std::domain_error If any argument is negative.
	/// @note Zero to the power zero is one. A bounded numerical result does not eliminate underlying arithmetic workspace requirements.
	[[nodiscard]] std::optional<BigInt> powBounded(BigInt base, BigInt exponent, const BigInt& limit);

	/// @brief Calculates an integer-order real root, truncated toward zero.
	/// @param num Radicand.
	/// @param order Nonzero integer root order; negative orders denote reciprocal roots.
	/// @pre All BigInt operands are normalised.
	/// @return The real root truncated toward zero.
	/// @throws std::domain_error If order is zero, num is negative with even order, or num is zero with negative order.
	/// @note Odd roots of negative values are supported. A negative order returns zero for magnitudes greater than one; valid unit radicands retain their exact value.
	[[nodiscard]] BigInt root(const BigInt& num, const BigInt& order);

	/// @brief Calculates the integer Euclidean norm of two coordinates.
	/// @param a First coordinate.
	/// @param b Second coordinate.
	/// @pre All BigInt operands are normalised.
	/// @return The floor of the square root of a*a + b*b.
	/// @note The sum of squares may require more storage than the final result.
	[[nodiscard]] BigInt hypot(const BigInt& a, const BigInt& b);

	/// @brief Calculates the integer Euclidean norm of three coordinates.
	/// @param a First coordinate.
	/// @param b Second coordinate.
	/// @param c Third coordinate.
	/// @pre All BigInt operands are normalised.
	/// @return The floor of the square root of a*a + b*b + c*c.
	/// @note The sum is evaluated before the root, without intermediate root truncation.
	[[nodiscard]] BigInt hypot(const BigInt& a, const BigInt& b, const BigInt& c);

	/// @brief Calculates the integer logarithm in a specified integer base.
	/// @param num Positive argument.
	/// @param base Integer base greater than one.
	/// @pre All BigInt operands are normalised.
	/// @return The largest nonnegative integer e for which base raised to e is at most num.
	/// @throws std::domain_error If num is nonpositive or base is at most one.
	[[nodiscard]] BigInt log(const BigInt& num, const BigInt& base);

	/// @brief Calculates the integer square root.
	/// @param num Nonnegative radicand.
	/// @pre All BigInt operands are normalised.
	/// @return The floor of the nonnegative square root of num.
	/// @throws std::domain_error If num is negative.
	/// @see root()
	[[nodiscard]] inline BigInt sqrt(const BigInt& num);

	/// @brief Calculates the integer cube root.
	/// @param num Signed radicand.
	/// @pre All BigInt operands are normalised.
	/// @return The real cube root of num truncated toward zero.
	/// @see root()
	[[nodiscard]] inline BigInt cbrt(const BigInt& num);

	/// @brief Calculates the integer decimal logarithm.
	/// @param num Positive argument.
	/// @pre All BigInt operands are normalised.
	/// @return The floor of the base-ten logarithm, equal to the exact decimal digit count minus one.
	/// @throws std::domain_error If num is nonpositive.
	[[nodiscard]] inline BigInt log10(const BigInt& num);

	/// @brief Calculates the integer binary logarithm.
	/// @param num Positive argument.
	/// @pre All BigInt operands are normalised.
	/// @return The floor of the base-two logarithm.
	/// @throws std::domain_error If num is nonpositive.
	/// @see log()
	[[nodiscard]] inline BigInt log2(const BigInt& num);

	/// @brief Calculates two raised to an integer power.
	/// @param num Exponent.
	/// @pre All BigInt operands are normalised.
	/// @return 2 raised to num for nonnegative num; zero for negative num.
	[[nodiscard]] inline BigInt exp2(const BigInt& num);

	// Number-theoretic foundations
	/// @brief Calculates the greatest common divisor of two signed integers.
	/// @param a First integer.
	/// @param b Second integer.
	/// @pre All BigInt operands are normalised.
	/// @return The nonnegative greatest common divisor of a and b.
	/// @note gcd(0, 0) returns zero.
	[[nodiscard]] BigInt gcd(BigInt a, BigInt b);

	/// @brief Calculates the least common multiple of two signed integers.
	/// @param a First integer.
	/// @param b Second integer.
	/// @pre All BigInt operands are normalised.
	/// @return The nonnegative least common multiple; zero if either operand is zero.
	[[nodiscard]] BigInt lcm(const BigInt& a, const BigInt& b);

	/// @brief Nonnegative greatest common divisor and signed Bezout coefficients.
	/// @see extendedGcd()
	struct ExtendedGcdResult {
		BigInt gcd; ///< Nonnegative greatest common divisor.
		BigInt x; ///< Coefficient of the first operand.
		BigInt y; ///< Coefficient of the second operand.
	};

	/// @brief Calculates the greatest common divisor and Bezout coefficients.
	/// @param a First signed integer.
	/// @param b Second signed integer.
	/// @pre All BigInt operands are normalised.
	/// @return A result satisfying a*x + b*y = gcd(a,b), with a nonnegative gcd.
	/// @note The coefficients are not unique. For two zero operands, all three result fields are zero.
	[[nodiscard]] ExtendedGcdResult extendedGcd(BigInt a, BigInt b);

	/// @brief Checks whether two signed integers are relatively prime.
	/// @param a First integer.
	/// @param b Second integer.
	/// @pre All BigInt operands are normalised.
	/// @return True if gcd(a,b) equals one; false otherwise.
	[[nodiscard]] bool isCoprime(const BigInt& a, const BigInt& b);

	/// @brief Calculates the Jacobi symbol of an integer modulo a positive odd integer.
	/// @param num Numerator, which may be negative.
	/// @param modulus Positive odd denominator.
	/// @pre All BigInt operands are normalised.
	/// @return -1, 0 or 1 according to the Jacobi symbol; the symbol with denominator one is one.
	/// @throws std::domain_error If modulus is nonpositive or even.
	/// @note For composite denominators, a result of one does not establish quadratic residuosity.
	[[nodiscard]] int jacobi(const BigInt& num, BigInt modulus);

	// Modular arithmetic
	/// @brief Calculates the canonical modular residue of a signed integer.
	/// @param num Integer to reduce.
	/// @param modulus Positive modulus.
	/// @pre All BigInt operands are normalised.
	/// @return The unique residue r with 0 <= r < modulus congruent to num.
	/// @throws std::domain_error If modulus is nonpositive.
	/// @note Unlike operator%, the returned residue is never negative.
	[[nodiscard]] BigInt mod(const BigInt& num, const BigInt& modulus);

	/// @brief Calculates a modular sum.
	/// @param a First addend.
	/// @param b Second addend.
	/// @param modulus Positive modulus.
	/// @pre All BigInt operands are normalised.
	/// @return The canonical residue of a + b modulo modulus.
	/// @throws std::domain_error If modulus is nonpositive.
	[[nodiscard]] BigInt addmod(const BigInt& a, const BigInt& b, const BigInt& modulus);

	/// @brief Calculates a modular product.
	/// @param a First factor.
	/// @param b Second factor.
	/// @param modulus Positive modulus.
	/// @pre All BigInt operands are normalised.
	/// @return The canonical residue of a * b modulo modulus.
	/// @throws std::domain_error If modulus is nonpositive.
	/// @note A reduced addition-and-doubling fallback avoids a full product when its workspace exceeds the container limit.
	[[nodiscard]] BigInt mulmod(const BigInt& a, const BigInt& b, const BigInt& modulus);

	/// @brief Calculates a multiplicative inverse modulo a positive integer.
	/// @param num Integer to invert.
	/// @param modulus Positive modulus.
	/// @pre All BigInt operands are normalised.
	/// @return The canonical inverse residue, or zero when modulus is one.
	/// @throws std::domain_error If modulus is nonpositive or an inverse does not exist.
	/// @note For modulus greater than one, an inverse exists exactly when gcd(num, modulus) is one.
	[[nodiscard]] BigInt modInverse(const BigInt& num, const BigInt& modulus);

	/// @brief Calculates modular exponentiation with a signed exponent.
	/// @param base Signed base.
	/// @param exponent Signed integer exponent.
	/// @param modulus Positive modulus.
	/// @pre All BigInt operands are normalised.
	/// @return The canonical residue of the power modulo modulus; zero for modulus one.
	/// @throws std::domain_error If modulus is nonpositive or a negative exponent requires a nonexistent modular inverse.
	/// @note For modulus greater than one, exponent zero returns one, including a zero base. Negative exponents use the modular inverse of the base.
	[[nodiscard]] BigInt powmod(const BigInt& base, BigInt exponent, const BigInt& modulus);

	// Combinatorics
	/// @brief Calculates the factorial of a nonnegative integer.
	/// @param val Factorial argument.
	/// @pre All BigInt operands are normalised.
	/// @return The exact factorial, with 0! equal to one.
	/// @throws std::domain_error If val is negative.
	/// @throws std::length_error If the conservative capacity bound proves the result cannot fit,
	/// or underlying container limits are exceeded.
	/// @note The capacity check is a sufficient rejection test, not a guarantee of successful allocation.
	[[nodiscard]] BigInt factorial(const BigInt& val);

	/// @brief Calculates the gamma function on positive integer arguments.
	/// @param val Positive integer argument.
	/// @pre All BigInt operands are normalised.
	/// @return The exact factorial (val - 1)!.
	/// @throws std::domain_error If val is nonpositive.
	/// @throws std::length_error If factorial exceeds storage capacity.
	/// @see factorial()
	[[nodiscard]] BigInt gamma(const BigInt& val);

	/// @brief Standard-named alias for the integer gamma function.
	/// @param num Positive integer argument.
	/// @pre All BigInt operands are normalised.
	/// @return The exact factorial (num - 1)!.
	/// @throws std::domain_error If num is nonpositive.
	/// @throws std::length_error If factorial exceeds storage capacity.
	/// @see gamma()
	[[nodiscard]] BigInt tgamma(const BigInt& num);

	/// @brief Calculates a binomial coefficient for nonnegative integer arguments.
	/// @param n Upper argument.
	/// @param k Lower argument.
	/// @pre All BigInt operands are normalised.
	/// @return The exact binomial coefficient, or zero if k > n.
	/// @throws std::domain_error If n or k is negative.
	/// @note Uses symmetry and integer cancellation; binomial(n, 0) equals one.
	[[nodiscard]] BigInt binomial(const BigInt& n, BigInt k);

	// Integer sequences
	/// @brief Consecutive Fibonacci values at indices n and n-1.
	/// @see fibonacciPair()
	struct FibonacciPair {
		BigInt current; ///< F(n), the value at the requested index.
		BigInt previous; ///< F(n-1), with F(-1) = 1.
	};

	/// @brief Calculates consecutive Fibonacci values using fast doubling.
	/// @param n Nonnegative index.
	/// @pre All BigInt operands are normalised.
	/// @return The pair (F(n), F(n-1)); at n = 0 the pair is (0, 1).
	/// @throws std::domain_error If n is negative.
	/// @see fibonacci()
	[[nodiscard]] FibonacciPair fibonacciPair(const BigInt& n);

	/// @brief Calculates the Fibonacci number at a signed integer index.
	/// @param n Signed index.
	/// @pre All BigInt operands are normalised.
	/// @return F(n), with F(0) = 0, F(1) = 1, and F(-k) = (-1)^(k+1) * F(k) for positive k.
	[[nodiscard]] BigInt fibonacci(const BigInt& n);

	/// @brief Calculates the Lucas number at a signed integer index.
	/// @param n Signed index.
	/// @pre All BigInt operands are normalised.
	/// @return L(n), with L(0) = 2, L(1) = 1, and L(-k) = (-1)^k * L(k) for positive k.
	[[nodiscard]] BigInt lucas(const BigInt& n);

	// Perfect-power predicates
	/// @brief Checks whether an integer is an exact square.
	/// @param num Integer to test.
	/// @pre All BigInt operands are normalised.
	/// @return True if an integer squared equals num; false for negative num.
	[[nodiscard]] bool isPerfectSquare(const BigInt& num);

	/// @brief Checks whether an integer is an exact cube.
	/// @param num Signed integer to test.
	/// @pre All BigInt operands are normalised.
	/// @return True if an integer cubed equals num; false otherwise.
	[[nodiscard]] bool isPerfectCube(const BigInt& num);

	/// @brief Checks whether an integer is an exact power of a specified order.
	/// @param num Signed integer to test.
	/// @param order Integer exponent at least two.
	/// @pre All BigInt operands are normalised.
	/// @return True if an integer raised to order equals num; false otherwise.
	/// @throws std::domain_error If order is less than two.
	/// @note Negative num cannot be an even power. Zero and one are perfect powers for every valid order; minus one is a perfect power for odd orders.
	[[nodiscard]] bool isPerfectPower(const BigInt& num, const BigInt& order);

	/// @brief Checks whether an integer is a perfect power of any integer order at least two.
	/// @param num Signed integer to test.
	/// @pre All BigInt operands are normalised.
	/// @return True if num can be written as an integer base raised to an integer exponent of at least two.
	/// @note Zero, one and minus one are perfect powers. Negative values require an odd exponent.
	[[nodiscard]] bool isPerfectPower(const BigInt& num);

	// Binary magnitude and counting
	/// @brief Checks whether an integer is a nonnegative integer power of two.
	/// @param num Integer to test.
	/// @pre All BigInt operands are normalised.
	/// @return True if num equals 2 raised to a nonnegative integer exponent; false for zero or negative values.
	[[nodiscard]] bool isPowerOfTwo(const BigInt& num);

	/// @brief Calculates the number of bits in the mathematical binary representation.
	/// @param num Nonnegative integer.
	/// @pre All BigInt operands are normalised.
	/// @return Zero for zero; otherwise the floor of log base two plus one.
	/// @throws std::domain_error If num is negative.
	[[nodiscard]] BigInt bitWidth(const BigInt& num);

	/// @brief Calculates the greatest power of two not exceeding an integer.
	/// @param num Nonnegative integer.
	/// @pre All BigInt operands are normalised.
	/// @return Zero for zero; otherwise the greatest power of two at most num.
	/// @throws std::domain_error If num is negative.
	[[nodiscard]] BigInt bitFloor(const BigInt& num);

	/// @brief Calculates the least power of two not less than an integer.
	/// @param num Nonnegative integer.
	/// @pre All BigInt operands are normalised.
	/// @return One for zero; otherwise the least power of two at least num.
	/// @throws std::domain_error If num is negative.
	/// @note The result may exceed the range of a native unsigned type even when num fits in that type.
	[[nodiscard]] BigInt bitCeil(const BigInt& num);

	/// @brief Counts set bits in the mathematical binary representation.
	/// @param num Nonnegative integer.
	/// @pre All BigInt operands are normalised.
	/// @return The number of one bits, or zero for zero.
	/// @throws std::domain_error If num is negative.
	[[nodiscard]] BigInt popcount(const BigInt& num);

	/// @brief Counts consecutive zero bits starting at the least significant bit.
	/// @param num Positive integer.
	/// @pre All BigInt operands are normalised.
	/// @return The multiplicity of two in num.
	/// @throws std::domain_error If num is nonpositive.
	/// @note Arbitrary-precision zero has no finite intrinsic trailing-zero count.
	[[nodiscard]] BigInt countrZero(const BigInt& num);

	/// @brief Counts consecutive one bits starting at the least significant bit.
	/// @param num Nonnegative integer.
	/// @pre All BigInt operands are normalised.
	/// @return The number of trailing one bits, or zero for an even argument.
	/// @throws std::domain_error If num is negative.
	[[nodiscard]] BigInt countrOne(const BigInt& num);

	// Random generation
	/// @brief Samples a uniformly distributed integer below an exclusive upper bound.
	/// @tparam URBG Type satisfying std::uniform_random_bit_generator.
	/// @param upperBound Positive exclusive upper bound.
	/// @param generator Caller-owned uniform random bit generator, advanced as needed.
	/// @pre All BigInt operands are normalised.
	/// @return A normalised integer r with 0 <= r < upperBound.
	/// @throws std::domain_error If upperBound is nonpositive.
	/// @throws std::logic_error If an internal raw-limb write unexpectedly rejects a generated limb.
	/// @note For upperBound equal to one, returns zero without advancing the generator. Uses rejection sampling for large ranges; the number of draws is not bounded.
	/// @warning No cryptographic-security or cross-standard-library sequence guarantee is provided.
	template <std::uniform_random_bit_generator URBG>
	[[nodiscard]] inline BigInt randomBelow(const BigInt& upperBound, URBG& generator);

} // namespace bigint

#endif // CSC_481_BIGINT_BIGINT_MATH_DECLARATION_HPP
