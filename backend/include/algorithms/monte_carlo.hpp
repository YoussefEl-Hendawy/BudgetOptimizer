#ifndef BUDGET_OPTIMIZER_ALGORITHMS_MONTE_CARLO_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_MONTE_CARLO_HPP

#include "models/allocation_result.hpp"

#include <cstdint>

namespace bo {

/**
 * @brief Randomized Monte Carlo Stress-Test Simulation.
 *
 * Perturbs each selected project's cost (skewed toward overruns) and realized
 * benefit across N trials using Xorshift64PRNG + Box-Muller normals, then ranks
 * outcomes via custom Merge Sort to report P5/P50/P95 percentiles and budget
 * compliance probability.
 *
 * Time Complexity:  O(T * m + T log T) where T = trials, m = selected projects
 * Space Complexity: O(T)
 */
MonteCarloResult runMonteCarloSimulation(
    const AlgorithmResult& allocationResult,
    double budgetLimit,
    int trials,
    double costVolatilityPct,
    double benefitVolatilityPct,
    std::uint64_t seed
);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_MONTE_CARLO_HPP
