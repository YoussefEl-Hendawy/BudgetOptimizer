#ifndef BUDGET_OPTIMIZER_ALGORITHMS_GREEDY_ALLOCATOR_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_GREEDY_ALLOCATOR_HPP

#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace bo {

/**
 * @brief Fractional Knapsack Greedy Allocator (Optimal under partial funding).
 *
 * Ranks projects by Benefit-to-Cost ratio (ROI) using custom Merge Sort or
 * Randomized QuickSort, takes whole projects while budget suffices, and takes
 * a fractional share of the first project that exceeds remaining budget.
 *
 * Time Complexity:  O(n log n)
 * Space Complexity: O(n)
 */
AlgorithmResult solveFractionalGreedy(
    const std::vector<Project>& projects,
    double effectiveBudget,
    const std::string& sortAlgorithm,
    std::uint64_t seed
);

/**
 * @brief Greedy 0/1 Heuristic for Indivisible Projects.
 *
 * Deliberately run alongside 0/1 Knapsack DP to demonstrate when and why Greedy
 * fails to find the global optimum on indivisible 0/1 items (e.g., high-ROI small
 * items stranding budget, or taking a medium ROI item that blocks a better pair).
 *
 * Time Complexity:  O(n log n)
 * Space Complexity: O(n)
 */
AlgorithmResult solveGreedy01Heuristic(
    const std::vector<Project>& projects,
    double effectiveBudget,
    SortCriterion criterion,
    const std::string& sortAlgorithm,
    std::uint64_t seed
);

/**
 * @brief Generates a clear human-readable explanation comparing 0/1 DP vs Greedy 0/1.
 */
std::string explainGreedyVsDPGap(
    const AlgorithmResult& dpResult,
    const AlgorithmResult& greedyResult
);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_GREEDY_ALLOCATOR_HPP
