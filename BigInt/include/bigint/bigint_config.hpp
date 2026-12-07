//
// Created by artyk on 11/21/26.
//

/// @file
/// @brief Compile-time configuration for the BigInt library.

#ifndef CSC_481_BIGINT_BIGINT_CONFIG_HPP
#define CSC_481_BIGINT_BIGINT_CONFIG_HPP

#ifndef DEBUGMODE
/// @brief Enables or disables BigInt diagnostic output (0 disables it, 1 enables it).
/// @note Defaults to 0. CMake's BIGINT_ENABLE_DIAGNOSTICS=ON supplies DEBUGMODE=1 through BigInt_sources;
/// OFF supplies no definition. Manual builds may supply the macro consistently via compiler definitions.
/// @warning All translation units compiling or consuming BigInt must use a consistent definition.
/// Do not redefine the macro in conflict with the build configuration.
/// @note Include this header before utils.hpp when using BigInt.
/// @note Enabled diagnostic output may propagate stream exceptions and affect exception specifications.
#define DEBUGMODE 0
#endif

#ifdef CSC_481_BIGINT_UTILS_HPP
#error Utils.hpp was included before bigint_config.hpp! Some default settings there overshadow settings here, so make sure ot fix the include order
#endif

#endif //CSC_481_BIGINT_BIGINT_CONFIG_HPP
