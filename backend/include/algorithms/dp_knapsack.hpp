#ifndef BUDGET_OPTIMIZER_ALGORITHMS_DP_KNAPSACK_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_DP_KNAPSACK_HPP

#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <vector>

namespace bo {

/**
 * @brief Computes a safe quantization step size for pseudo-polynomial DP capacity B_units.
 *
 * If requestedStep > 0, it is honored unless totalBudget / requestedStep exceeds maxCellsCap,
 * in which case it scales up cleanly to protect memory and runtime.
 * If requestedStep <= 0, auto-selects a clean step so capacity units stay around 200..1000.
 */
double computeEffectiveUnitStep(double totalBudget, double requestedStep, int maxUnitsLimit = 2500);

/**
 * @brief 0/1 Knapsack (Bottom-Up Tabulation + Path Reconstruction).
 *
 * Exact optimal allocation for indivisible (0/1) projects within budget B.
 * Time Complexity:  O(n * B_units)
 * Space Complexity: O(n * B_units) for full table & path reconstruction
 */
AlgorithmResult solveZeroOneBottomUp(
    const std::vector<Project>& projects,
    double effectiveBudget,
    double unitStep
);

/**
 * @brief 0/1 Knapsack (Top-Down Memoization + Path Reconstruction).
 *
 * Recursive DP with memoization table memo[i][remB] for side-by-side comparison
 * with bottom-up tabulation.
 * Time Complexity:  O(n * B_units)
 * Space Complexity: O(n * B_units) + O(n) recursion stack
 */
AlgorithmResult solveZeroOneTopDown(
    const std::vector<Project>& projects,
    double effectiveBudget,
    double unitStep
);

/**
 * @brief Bounded (Multi-Unit) & Sector-Constrained Dynamic Programming.
 *
 * Handles:
 *  - Multi-unit / scalable projects (0 .. project.maxUnits)
 *  - Sector minimum & maximum budget caps (SectorConstraint)
 *  - Mutually exclusive project groups (mutexGroup: at most 1 selected)
 *  - Directed project dependencies (dependsOnId)
 *
 * Time Complexity:  O(S * B_units^2 + sum(k_i) * B_units) in constrained mode,
 *                   or O(B_units * sum(maxUnits_i)) when unconstrained.
 * Space Complexity: O(S * B_units * 2^D) where D is the number of active prerequisite IDs.
 */
AlgorithmResult solveBoundedAndConstrainedDP(
    const std::vector<Project>& projects,
    const std::vector<SectorConstraint>& sectorConstraints,
    double effectiveBudget,
    double unitStep,
    bool enforceConstraints
);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_DP_KNAPSACK_HPP
