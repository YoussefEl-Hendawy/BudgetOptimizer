#ifndef BUDGET_OPTIMIZER_ALGORITHMS_PRNG_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_PRNG_HPP

#include <cstdint>

namespace bo {

/**
 * @brief From-scratch Xorshift64* pseudo-random number generator.
 *
 * Implemented manually instead of std::mt19937 so that all randomized logic
 * (Las Vegas QuickSort pivot selection and Monte Carlo sampling) relies purely
 * on explicit algorithmic state transitions.
 */
class Xorshift64PRNG {
public:
    explicit Xorshift64PRNG(std::uint64_t seed = 42);

    /// Resets generator state (maps 0 to a fixed non-zero constant).
    void seed(std::uint64_t s);

    /// Generates a uniformly distributed 64-bit unsigned integer.
    std::uint64_t nextUInt64();

    /// Generates a uniformly distributed integer in [minVal, maxVal] (inclusive).
    int nextInt(int minVal, int maxVal);

    /// Generates a uniformly distributed double in [0.0, 1.0).
    double nextDouble01();

    /// Generates an approximate standard normal N(0, 1) sample via Box-Muller transform.
    double nextStandardNormal();

private:
    std::uint64_t state_;
};

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_PRNG_HPP
