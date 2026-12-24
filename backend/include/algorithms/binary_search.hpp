#ifndef BUDGET_OPTIMIZER_ALGORITHMS_BINARY_SEARCH_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_BINARY_SEARCH_HPP

#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <vector>

namespace bo {

/**
 * @brief Binary Search for Budget Sensitivity Analysis.
 *
 * Uses monotonicity of optimal benefit f(B) with respect to budget B to find
 * the minimum budget B* such that 0/1 Knapsack DP achieves >= targetBenefit.
 * Also computes a sensitivity curve comparing DP, Fractional Greedy, and Greedy 0/1
 * across budget levels from 0 to maxBudget.
 *
 * Time Complexity:  O(n * B_units + log(B_units)) for exact search + O(P * n log n) curve
 * Space Complexity: O(B_units)
 */
BinarySearchResult analyzeBudgetSensitivity(
    const std::vector<Project>& projects,
    double maxBudget,
    double unitStep,
    double targetBenefit,
    int numCurvePoints,
    const std::string& sortAlgorithm,
    std::uint64_t seed
);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_BINARY_SEARCH_HPP
