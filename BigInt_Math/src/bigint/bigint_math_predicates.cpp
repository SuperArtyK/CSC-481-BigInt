//
// Created by artyk on 12/10/26.
//

/// @file
/// @brief Predicates mathematics implementation.

#include "bigint/bigint_math.hpp"
#include "bigint_math_detail.hpp"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>

namespace bigint::detail {

	/// @brief Builds a compile-time table of attainable power residues.
	/// @tparam Modulus Residue modulus, at least two, at most 2^32 and dividing STORAGE_MASK.
	/// @tparam Order Integer power order, at least two.
	/// @return Boolean table indexed by residue, true for attainable residues.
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

	/// @brief Rejects impossible power candidates using low-limb residues.
	/// @tparam Order Integer power order, at least two.
	/// @param num Integer to test by magnitude.
	/// @pre num is normalised.
	/// @return True if both residue filters pass; false if the magnitude cannot be an Order-th power.
	/// @note Passing the filters does not prove that the value is a perfect power.
	template <unsigned int Order>
	[[nodiscard]] inline bool hasPowerResidue(const BigInt& num) {
		static constexpr auto residues256 = makePowerResidueTable<256, Order>();

		static constexpr auto residues100 = makePowerResidueTable<100, Order>();

		const limb_t low = num.getFirstLimb();

		return residues256[low % 256] && residues100[low % 100];
	}

	/// @brief Checks whether a candidate exponent is prime using trial division.
	/// @tparam Integer Native integer or BigInt type.
	/// @param order Candidate exponent.
	/// @pre A BigInt argument is normalised.
	/// @return True if order is prime; false otherwise.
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

} // namespace bigint::detail

namespace bigint {

	[[nodiscard]] bool isPerfectSquare(const BigInt& num) {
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

	[[nodiscard]] bool isPerfectCube(const BigInt& num) {
		if (num.isZero() || num == 1 || num == -1) {
			return true;
		}

		if (!detail::hasPowerResidue<3>(num)) {
			return false;
		}

		const BigInt candidate = bigint::cbrt(num);

		return candidate * candidate * candidate == num;
	}

	[[nodiscard]] bool isPerfectPower(const BigInt& num, const BigInt& order) {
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

	[[nodiscard]] bool isPerfectPower(const BigInt& num) {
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

} // namespace bigint
