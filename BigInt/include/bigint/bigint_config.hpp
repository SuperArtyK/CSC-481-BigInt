//
// Created by artyk on 11/21/26.
//

/// @file
/// @brief Compile-time diagnostic settings and magnitude representation for the BigInt library.
/// @details The supported representation uses std::uint64_t limbs in base 10^18.
/// The definitions here are shared by BigInt, limb arithmetic and utility headers.
/// Alternative limb types or radices are not supported merely by changing these definitions.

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
/// @note utils.hpp includes this header automatically, so either header may be included first.
/// @note Diagnostic mode is independent of the CMake Debug or Release build type.
/// @note Enabled diagnostic output may propagate stream exceptions and affect exception specifications.
#define DEBUGMODE 0
#endif

// The current arithmetic implementation uses uint64_t limbs in base 10^18.
// Changing the representation requires reviewing the arithmetic and conversion
// assumptions throughout the library; alternative limb types are not supported.
/// @brief Unsigned integer type used to store a decimal magnitude limb.
/// @see BigInt
typedef std::uint64_t limb_t;

/// @brief Number of decimal digits represented by a full magnitude limb (18 in the supported representation).
/// @note Leaves native-width headroom for arithmetic intermediates.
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
/// @note This is a radix, not a bitwise mask. Taking a nonnegative magnitude modulo STORAGE_MASK
/// extracts its least significant decimal limb.
/// @see limb_t
constexpr limb_t STORAGE_MASK = powersOf10[LIMB_DIGITS];

/// @brief Maximum valid magnitude limb value (STORAGE_MASK - 1), not the native type's maximum.
/// @see limb_t
/// @see STORAGE_MASK
constexpr limb_t STORAGE_MAX = STORAGE_MASK - 1;

inline constexpr std::size_t MAX_LIMB_COUNT_ESTIMATE = std::numeric_limits<std::size_t>::max() / sizeof(limb_t);



#endif //CSC_481_BIGINT_BIGINT_CONFIG_HPP
