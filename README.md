# CSC-481-BigInt

An arbitrary-precision signed integer library developed in C++23 for the CSC 481 course project. BigInt stores magnitudes in decimal limbs with a separate sign; the supported magnitude is limited by available memory and container capacity rather than a fixed native integer width.

The project separates the reusable integer implementation from optional mathematical extensions and an interactive evaluator.

## Project components

| Component | Purpose | Status |
| --- | --- | --- |
| `BigInt` | Reusable signed integer arithmetic and conversion library. | Implemented, with automated tests and API documentation. |
| `BigInt_Math` | Optional higher-level integer mathematics built on Core. | Integer mathematics implemented, with automated tests and documented API contracts. |
| `EvaluatorDemo` (`demo/`) | Interactive calculator demonstrating the library. | BigInt-based arithmetic, variables, display commands and factorials; see the current limitations below. |

The full project configures all three modules, but consumers of the Core library do not need to depend on the mathematical extensions or evaluator.

## Core functionality

- Construction and assignment from native integers, finite floating-point values (truncated toward zero), and explicit decimal text.
- Addition, subtraction, multiplication, division, remainder, combined quotient/remainder (`divmod`), unary operations and increment/decrement.
- Left and right shifts with arbitrary-precision nonnegative integer counts.
- Comparisons with BigInt, native integral and floating-point values, and decimal strings in either operand order.
- Exact decimal and rounded scientific formatting, stream input/output, and checked native numeric conversions.
- Representation inspection, limb mutation, normalization, digit counting, and numerical predicates.

Numerical operations require normalized BigInt operands unless otherwise documented. Use `normalise()` after raw representation edits when necessary. Division truncates toward zero; right shift implements floor division by a power of two. Consult the API reference and SRS for the precise preconditions, input grammar and exception guarantees.

## Math functionality

BigInt_Math provides integer-domain operations in namespace `bigint`, including:

| Category | Functions |
| --- | --- |
| General arithmetic | `abs`, `fdim`, `fma`, `copysign`, `midpoint`, `lerp` |
| Powers, roots and logarithms | `pow`, `powBounded`, `exp2`, `exp10`, `root`, `sqrt`, `cbrt`, `hypot`, `log` (explicit integer base), `log2`, `log10` |
| Number theory | `gcd`, `lcm`, `extendedGcd`, `isCoprime`, `jacobi` |
| Modular arithmetic | `mod`, `addmod`, `mulmod`, `modInverse`, `powmod` |
| Combinatorics and sequences | `factorial`, `gamma`, `tgamma`, `binomial`, `fibonacciPair`, `fibonacci`, `lucas` |
| Perfect-power predicates | `isPerfectSquare`, `isPerfectCube`, `isPerfectPower` |
| Binary utilities | `isPowerOfTwo`, `bitWidth`, `bitFloor`, `bitCeil`, `popcount`, `countrZero`, `countrOne` |
| Random generation | `randomBelow` with a caller-supplied uniform random bit generator |

The square-root and general root functions proposed in the SRS as `isqrt` and `iroot` are available as `sqrt` and `root`. Math operates on normalized BigInt operands. Results are exact integers or specified integer truncations; domain restrictions are documented in the API reference. Intermediate calculations may require more storage than their final results. There is no arbitrary-precision fractional type or general transcendental mathematics implementation. Random generation does not provide cryptographic security guarantees.

## Requirements

- A C++23-capable compiler and standard library (GCC, Clang or MSVC).
- CMake 3.23 or later, including CTest.
- Ninja for the supplied CMake presets.
- Git and network access for the initial GoogleTest fetch when `BUILD_TESTING=ON` (or a previously populated dependency cache).
- Optional documentation tools: Doxygen and Graphviz (`dot`). The checked-in API documentation is generated with Doxygen 1.18.0.

The GitHub Actions matrix configures the following environments. Additional presets exist, but are not all exercised by CI.

| Environment | Debug preset | Release preset |
| --- | --- | --- |
| Linux / GCC | `gcc-native-debug-asan` | `gcc-native-release` |
| Linux / Clang | `clang-native-debug-asan` | `clang-native-release` |
| Windows / MSVC | `msvc-native-debug` | `msvc-native-release` |

The minimum compiler versions have not been established independently of the C++23 and standard-library requirements. Use a recent toolchain. On Windows, run commands from a Visual Studio Developer Command Prompt or Developer PowerShell with MSVC and Ninja available.

## Build and test

Clone the repository and run commands from its root. For work under review, check out the relevant feature branch before configuring.

```sh
git clone https://github.com/SuperArtyK/CSC-481-BigInt.git
cd CSC-481-BigInt
cmake --list-presets
```

Linux, GCC (Debug with AddressSanitizer):

```sh
cmake --preset gcc-native-debug-asan -DBUILD_TESTING=ON
cmake --build --preset gcc-native-debug-asan --parallel
ctest --preset gcc-native-debug-asan --output-on-failure
```

Linux, Clang (Release):

```sh
cmake --preset clang-native-release -DBUILD_TESTING=ON
cmake --build --preset clang-native-release --parallel
ctest --preset clang-native-release --output-on-failure
```

Windows, MSVC (Debug):

```sh
cmake --preset msvc-native-debug -DBUILD_TESTING=ON
cmake --build --preset msvc-native-debug --parallel
ctest --preset msvc-native-debug --output-on-failure
```

Use the same preset name for configure, build and test. Presets use distinct directories under `build/`. To run only Core tests, for example:

```sh
ctest --preset gcc-native-debug-asan -L '^BigInt$' --output-on-failure
```

CTest discovers GoogleTest cases and registers separate diagnostic and resource-failure checks. It also compiles and links the three playground/evaluator targets without executing them. Use `ctest --preset gcc-native-debug-asan -N` to list tests after building.

### Build without development tests

GoogleTest is a development dependency, not a dependency of the library. To build just the Core playground without fetching GoogleTest:

```sh
cmake --preset gcc-native-release -B build/core-only -DBUILD_TESTING=OFF
cmake --build build/core-only --target BigInt --parallel
```

This configures the project but builds only the requested target and its dependencies. The separate build directory avoids changing the test configuration of the normal preset.

### Diagnostic output

Diagnostics are disabled by default, independently of Debug or Release mode. To enable them consistently for Core and its consumers, configure a separate build directory:

```sh
cmake --preset gcc-native-debug -B build/core-diagnostics -DBUILD_TESTING=ON -DBIGINT_ENABLE_DIAGNOSTICS=ON
cmake --build build/core-diagnostics --parallel
ctest --test-dir build/core-diagnostics --output-on-failure
```

The CMake option propagates `DEBUGMODE=1` through `BigInt_sources`; manual builds must use a consistent configuration in every translation unit. The isolated allocation-failure test intentionally skips when diagnostics are enabled. The utility-only diagnostic tests exercise both modes independently.

## Run the executables

With the standard Ninja presets, executables are normally placed in the corresponding module subdirectories of `build/<preset>/`.

For example, after the GCC build above:

```sh
./build/gcc-native-debug-asan/BigInt/BigInt
./build/gcc-native-debug-asan/BigInt_Math/BigInt_Math
./build/gcc-native-debug-asan/demo/EvaluatorDemo
```

For the Windows Debug preset, in Developer PowerShell:

```
.\build\msvc-native-debug\BigInt\BigInt.exe
.\build\msvc-native-debug\BigInt_Math\BigInt_Math.exe
.\build\msvc-native-debug\demo\EvaluatorDemo.exe
```

The Core and Math playgrounds are separate executables for experimenting with their respective APIs. The evaluator uses BigInt for stored values and arithmetic, and BigInt_Math for factorials.

Example evaluator inputs (without prompts):

```text
n = 25
n!
@showdigits ans
@showscientific ans
@exit
```

The factorial result is exactly `15511210043330985984000000`, displayed in full by `@showdigits ans`.

The current evaluator supports single operands, arithmetic with one of `+`, `-`, `*`, `/`, `%`, assignment from a single operand, postfix factorial (`!`), and the display/session commands. It is not a general expression parser. In particular, shift syntax and assignment of a binary expression are not implemented in the evaluator, although Core supports shifts. Ordinary variable names are normalized to lowercase. Decimal-point literals are converted to integers rather than evaluated using a separate fractional arithmetic mode. The evaluator exposes factorials, not the complete Math API; use the C++ library directly for other Math operations.

## Use the library

Include the umbrella header `bigint/bigint.hpp` and compile the Core sources into the consuming target. For example:

```cpp
#include <iostream>
#include "bigint/bigint.hpp"

int main() {
    const BigInt a("100000000000000000000");
    const BigInt b(7);
    const BigInt sum = a + b;
    std::cout << sum.toStringDec() << '\n';
}
```

Expected output: `100000000000000000007`.

The project uses CMake INTERFACE targets that propagate source files, include directories and usage requirements rather than producing a separately compiled static or shared library. Within this project, link a consuming executable to `BigInt_sources`:

```cmake
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE BigInt_sources)
```

`BigInt_sources` must already be defined (for example, by adding the repository as a CMake subdirectory). For an external project using the repository as a subdirectory, configure with `BUILD_TESTING=OFF` if you do not need its development tests. Avoid separately adding the same Core implementation files to a consuming target. The Core executable's `main.cpp`, `private/`, and test directories are not propagated by `BigInt_sources`.

### Use BigInt_Math

Include the Math umbrella header and link the consuming target against `BigInt_Math_sources`, which supplies Math and its Core dependency:

```cpp
#include <iostream>
#include "bigint/bigint_math.hpp"

int main() {
    const BigInt n = bigint::factorial(25);
    std::cout << n.toStringDec() << '\n';
}
```

Expected output: `15511210043330985984000000`.

```cmake
add_executable(my_math_app main.cpp)
target_link_libraries(my_math_app PRIVATE BigInt_Math_sources)
```

For manual builds, compile both the Core and Math implementation sources, with both include directories and consistent Core configuration settings. The Math playground and test sources are not part of the reusable library.

To run only the Math tests after building with testing enabled:

```sh
ctest --preset gcc-native-debug-asan -L '^BigInt_Math$' --output-on-failure
```

`EvaluatorDemo_sources` inherits the library targets. There is no installed-package or prebuilt binary distribution workflow defined by the current build configuration.

## Documentation and contributing

- [Software Requirements Specification](docs/SRS.md) describes project requirements and API contracts.
- The generated Doxygen API reference is checked in under `docs/doxygen/html/`. Open `docs/doxygen/html/index.html` locally in a browser; in Doxygen, the class and file indexes provide the API reference.
- [Contributing](CONTRIBUTING.md) explains branch, review, testing and documentation conventions.
- [CLion workflow](CLION_WORKFLOW.md) provides practical IDE instructions.

Running `doxygen Doxyfile` from the repository root updates the tracked output directory. See the CLion workflow for a temporary preview and the contributor guide for checked-in documentation updates. The evaluator's documentation coverage is still in progress.

## License

MIT License; see the repository's `LICENSE` file.
