//
// Created by artyk on 10/30/26.
//

/// @file
/// @brief Public umbrella header for the BigInt library.
/// @details Include @c bigint/bigint.hpp to use the complete BigInt class and its inline/template definitions.
/// CMake consumers can link against the BigInt_sources INTERFACE target, which supplies the headers,
/// Core implementation sources, C++23 requirement and selected diagnostic configuration.
/// Manual builds must compile the Core implementation sources and use consistent configuration
/// settings in every translation unit that compiles or consumes BigInt.
/// @see bigint_config.hpp
/// @see BigInt

#ifndef CSC_481_BIGINT_BIGINT_HPP
#define CSC_481_BIGINT_BIGINT_HPP

#include "bigint_config.hpp"
#include "bigint_declaration.hpp"
#include "limb_arithmetic.hpp"
#include "bigint_construction.hpp"
#include "bigint_accessors.hpp"
#include "bigint_comparison.hpp"
#include "bigint_conversion.hpp"
#include "bigint_arithmetic.hpp"


#endif //CSC_481_BIGINT_BIGINT_HPP
