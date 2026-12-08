//
// Created by artyk on 11/21/26.
//

/// @file
/// @brief Compile-time configuration for the BigInt library.

#ifndef CSC_481_BIGINT_BIGINT_CONFIG_HPP
#define CSC_481_BIGINT_BIGINT_CONFIG_HPP

#include <cstddef>
#include <cstdint>
#include <limits>

// Use the default only when the build has not supplied a definition.
#ifndef DEBUGMODE
/// @brief Enables or disables BigInt diagnostic output (0 disables it, 1 enables it).
/// @note Defaults to 0. CMake's BIGINT_ENABLE_DIAGNOSTICS=ON supplies DEBUGMODE=1 through BigInt_sources;
/// OFF supplies no definition. Manual builds may supply the macro consistently via compiler definitions.
/// @warning All translation units compiling or consuming BigInt must use a consistent definition.
/// Do not redefine the macro in conflict with the build configuration.
/// @note utils.hpp includes this configuration header automatically.
/// @note Enabled diagnostic output may propagate stream exceptions and affect exception specifications.
#define DEBUGMODE 0
#endif

// The current arithmetic implementation uses uint64_t limbs in base 10^18.
// Changing the representation requires reviewing the arithmetic and conversion
// assumptions throughout the library; alternative limb types are not supported.
/// @brief Unsigned integer type used to store a decimal magnitude limb.
/// @see BigInt
typedef std::uint64_t limb_t;

/// @brief Number of decimal digits represented by a full magnitude limb.
/// @see limb_t
constexpr std::size_t LIMB_DIGITS = std::numeric_limits<limb_t>::digits10 - 1;

/// @brief List of powers of 10 that would be used when working with the limb type.
/// @todo Create a system to fill the table programmatically for each type
/// @warning This table is only valid for std::uint64_t
constexpr limb_t powersOf10[]{
	1,
	10,
	100,
	1000,
	10000,
	100000,
	1000000,
	10000000,
	100000000,
	1000000000,
	10000000000,
	100000000000,
	1000000000000,
	10000000000000,
	100000000000000,
	1000000000000000,
	10000000000000000,
	100000000000000000,
	1000000000000000000,
	10000000000000000000ull
};

/// @brief Radix of the magnitude representation (10 raised to LIMB_DIGITS).
/// @note value % STORAGE_MASK extracts the least significant decimal limb.
/// @see limb_t
constexpr limb_t STORAGE_MASK = powersOf10[LIMB_DIGITS];

/// @brief The maximum value that the limb can store
/// @see limb_t
/// @see STORAGE_MASK
constexpr limb_t STORAGE_MAX = STORAGE_MASK - 1;

#endif //CSC_481_BIGINT_BIGINT_CONFIG_HPP
