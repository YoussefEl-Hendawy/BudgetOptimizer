#ifndef BUDGET_OPTIMIZER_ALGORITHMS_SORTING_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_SORTING_HPP

#include "algorithms/prng.hpp"
#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace bo {

/**
 * @brief Performance metrics and trace captured during a custom sort run.
 */
struct SortMetrics {
    std::uint64_t comparisons = 0;
    std::uint64_t movesOrSwaps = 0;
    double executionTimeUs = 0.0;
    std::vector<StepTrace> trace;
};

/**
 * @brief Compares two projects according to the requested ranking criterion.
 * @return true if 'a' should appear strictly before 'b' in the sorted order.
 */
bool projectComesBefore(const Project& a, const Project& b, SortCriterion criterion);

/**
 * @brief Converts a SortCriterion enum to a readable string label.
 */
std::string sortCriterionToString(SortCriterion criterion);

/**
 * @brief Parses a string ("roi", "benefit", "cost", "priority") into SortCriterion.
 */
SortCriterion parseSortCriterion(const std::string& name);

/**
 * @brief Custom Divide-and-Conquer Merge Sort (O(n log n) worst-case) implemented from scratch.
 *
 * Uses a single reusable scratch buffer to avoid repeated allocations during merge steps.
 */
SortMetrics mergeSortProjects(
    std::vector<Project>& projects,
    SortCriterion criterion,
    bool captureTrace = false
);

/**
 * @brief Custom Las Vegas Randomized QuickSort (O(n log n) expected) implemented from scratch.
 *
 * Chooses a uniformly random pivot in [low, high] via Xorshift64PRNG and performs
 * Lomuto/Hoare-style partitioning so adversarial sorted inputs do not degrade to O(n^2).
 */
SortMetrics randomizedQuickSortProjects(
    std::vector<Project>& projects,
    SortCriterion criterion,
    Xorshift64PRNG& rng,
    bool captureTrace = false
);

/**
 * @brief Runs both Merge Sort and Randomized QuickSort on copies of the project list
 *        to benchmark comparisons, swaps/writes, and runtime side-by-side.
 */
SortingBenchmark benchmarkSorters(
    const std::vector<Project>& projects,
    SortCriterion criterion,
    std::uint64_t seed
);

/**
 * @brief Custom Merge Sort for raw doubles in ascending order (used for Monte Carlo percentiles).
 */
void mergeSortDoubles(std::vector<double>& values, std::uint64_t& opsCount);

/**
 * @brief Custom Merge Sort for InfrastructureEdge by ascending cost (used by Kruskal's MST).
 */
void mergeSortEdges(std::vector<InfrastructureEdge>& edges, std::uint64_t& opsCount);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_SORTING_HPP
