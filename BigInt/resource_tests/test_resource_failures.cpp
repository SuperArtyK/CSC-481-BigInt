// Isolated allocation-failure test: do not link this replacement allocator
// into GoogleTest, the playground, or a consuming application.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <utility>
#include "bigint/bigint.hpp"

namespace {
    // Intercept ordinary (not over-aligned) C++ allocations on this thread.
    // The window fails exactly one allocation, then automatically disarms.
    thread_local bool armed = false;
    thread_local bool injected = false;
    thread_local std::size_t remaining = 0;

    void* allocate(const std::size_t size) {
        if (armed) {
            if (remaining == 0) {
                armed = false;
                injected = true;
                throw std::bad_alloc();
            }
            --remaining;
        }
        if (void* ptr = std::malloc(size == 0 ? 1 : size)) {
            return ptr;
        }
        throw std::bad_alloc();
    }

    class FailureWindow {
    public:
        explicit FailureWindow(const std::size_t index) noexcept {
            remaining = index;
            injected = false;
            armed = true;
        }
        ~FailureWindow() { armed = false; }
        FailureWindow(const FailureWindow&) = delete;
        FailureWindow& operator=(const FailureWindow&) = delete;
    };
}

void* operator new(std::size_t size) { return allocate(size); }
void* operator new[](std::size_t size) { return allocate(size); }
void operator delete(void* ptr) noexcept { std::free(ptr); }
void operator delete[](void* ptr) noexcept { std::free(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { std::free(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { std::free(ptr); }

namespace bigint_test {
    // This executable is independent of the GoogleTest executable and has its
    // own test-only Inspector definition. Empty storage is a permitted state.
    struct Inspector {
        /// @brief Establishes empty storage with a negative sign for restoration tests.
        /// @param value BigInt whose stored representation is replaced.
        /// @note Leaves a valid but non-normalized object; restore normalization before numerical use.
        static void makeEmpty(BigInt& value) {
            value.m_lstDigits.clear();
            value.m_bNegative = true;
        }
    };
}

namespace {
    void require(const bool condition, const char* message) {
        if (!condition) {
            std::fprintf(stderr, "Resource-failure test: %s\n", message);
            std::abort();
        }
    }

    bool sameRepresentation(const BigInt& lhs, const BigInt& rhs) {
        if (lhs.getLimbCount() != rhs.getLimbCount() ||
            lhs.isNegative() != rhs.isNegative()) {
            return false;
        }
        for (std::size_t i = 0; i < lhs.getLimbCount(); ++i) {
            if (lhs.getLimb(i) != rhs.getLimb(i)) {
                return false;
            }
        }
        return true;
    }

    void inspectAndRecover(BigInt& value) {
        require(!armed, "recovery ran inside allocation-failure window");
        for (std::size_t i = 0; i < value.getLimbCount(); ++i) {
            require(value.getLimb(i) <= STORAGE_MAX, "out-of-range stored limb");
        }
        // Never use numerical comparisons before normalization is established.
        BigInt copy(value);
        require(sameRepresentation(copy, value), "copy of remaining state differs");
        copy.normalise();
        require(copy.isNormalised(), "normalization failed after disarming");
        value = 42;
        require(value.isNormalised(), "assignment did not restore normalization");
        require(value == 42, "restored object is not numerically usable");
    }

    struct Attempt { bool hit; bool threw; };

    template <typename Operation>
    Attempt attempt(const std::size_t index, Operation&& operation) {
        bool threw = false;
        try {
            FailureWindow window(index);
            std::forward<Operation>(operation)();
        }
        catch (const std::bad_alloc&) {
            threw = true;
        }
        require(!armed, "allocation-failure window did not disarm");
        require(!threw || injected, "unexpected real allocation failure");
        return {injected, threw};
    }

    BigInt dense(const std::size_t limbs) {
        BigInt value(0);
        for (std::size_t i = 0; i < limbs; ++i) {
            require(value.setLimbRaw(i, STORAGE_MAX), "failed to construct test operand");
        }
        require(value.isNormalised(), "invalid test operand");
        return value;
    }

    // Reconstruct the initial state for each allocation index. Stop once the
    // requested allocation is not reached; do not assume a deque block size.
    template <typename Setup, typename Operation>
    void exercise(const char* name, Setup setup, Operation operation,
                  const bool mustAllocate = false) {
        constexpr std::size_t limit = 256;
        std::size_t failures = 0;
        std::size_t absorbed = 0;
        bool completed = false;
        for (std::size_t index = 0; index < limit; ++index) {
            auto [value, rhs] = setup();
            const Attempt result = attempt(index, [&] { operation(value, rhs); });
            if (result.threw) {
                ++failures;
            } else if (result.hit) {
                ++absorbed;
            }
            inspectAndRecover(value);
            inspectAndRecover(rhs);
            if (!result.hit) {
                completed = true;
                break;
            }
        }
        require(!mustAllocate || failures != 0, "required allocation failure was not observed");
        std::printf("%s: %zu propagated, %zu absorbed; %s\n", name, failures,
            absorbed, completed ? "allocation sweep completed" : "bounded sweep limit reached");
    }

    // Find a real carry-append failure after mutation. Addition has no scratch
    // allocation for this operand pair; shifting may allocate a count copy
    // first. Sweep both the limb count and allocation index without requiring
    // any particular standard-library allocation layout.
    template <typename Operation>
    void searchPartialMutation(const char* name, Operation operation) {
        constexpr std::size_t limbLimit = 1024;
        constexpr std::size_t allocationLimit = 32;
        for (std::size_t limbs = 1; limbs <= limbLimit; ++limbs) {
            const BigInt original = dense(limbs);
            const BigInt one(1);
            for (std::size_t index = 0; index < allocationLimit; ++index) {
                BigInt value(original);
                const Attempt result = attempt(index, [&] { operation(value, one); });
                const bool partial = result.threw && !sameRepresentation(value, original);
                if (result.hit) {
                    inspectAndRecover(value);
                }
                if (partial) {
                    std::printf("%s: observed failure after mutation at %zu limbs, allocation %zu\n",
                        name, limbs, index);
                    return;
                }
                if (!result.hit) {
                    break;
                }
            }
        }
        std::printf("%s: post-mutation failure not reached within bounded search\n", name);
    }
}

int main() {
    if constexpr (DEBUGMODE != 0) {
        std::puts("Resource-failure injection requires diagnostics disabled.");
        return 77;
    }

    const auto ordinary = [] { return std::pair{BigInt(17), dense(128)}; };
    exercise("move construction", ordinary, [](BigInt& value, BigInt& rhs) {
        static_cast<void>(rhs);
        BigInt moved(std::move(value));
    });
    exercise("copy assignment", ordinary, [](BigInt& value, const BigInt& rhs) {
        value = rhs;
    });
    exercise("raw limb extension", ordinary, [](BigInt& value, const BigInt&) {
        require(value.setLimbRaw(2048, 1), "valid raw write rejected");
    }, true);
    exercise("normalizing limb extension", ordinary, [](BigInt& value, const BigInt&) {
        require(value.setLimb(2048, 1), "valid normalizing write rejected");
    }, true);
    exercise("addition resize", ordinary, [](BigInt& value, const BigInt& rhs) {
        value += rhs;
    });
    exercise("multiplication scratch", [] { return std::pair{dense(12), dense(9)}; },
        [](BigInt& value, const BigInt& rhs) { value *= rhs; }, true);
    const auto division = [] { return std::pair{dense(4), BigInt("1000000000000000001")}; };
    exercise("division scratch", division, [](BigInt& value, const BigInt& rhs) { value /= rhs; });
    exercise("remainder scratch", division, [](BigInt& value, const BigInt& rhs) { value %= rhs; });
    exercise("left shift", [] { return std::pair{dense(128), BigInt(19)}; },
        [](BigInt& value, const BigInt& rhs) { value <<= rhs; });
    exercise("right shift", [] { return std::pair{-dense(128), BigInt(19)}; },
        [](BigInt& value, const BigInt& rhs) { value >>= rhs; });
    exercise("setToZero", ordinary, [](BigInt& value, const BigInt&) { value.setToZero(); });
    exercise("normalize empty storage", [] {
        BigInt value(0);
        bigint_test::Inspector::makeEmpty(value);
        return std::pair{std::move(value), BigInt(0)};
    }, [](BigInt& value, const BigInt&) { value.normalise(); });

    searchPartialMutation("addition carry append", [](BigInt& value, const BigInt& one) {
        value += one;
    });
    searchPartialMutation("left-shift carry append", [](BigInt& value, const BigInt& one) {
        value <<= one;
    });
    return 0;
}
