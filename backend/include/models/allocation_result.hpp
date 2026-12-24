#ifndef BUDGET_OPTIMIZER_MODELS_ALLOCATION_RESULT_HPP
#define BUDGET_OPTIMIZER_MODELS_ALLOCATION_RESULT_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace bo {

/**
 * @brief One project's allocation outcome inside an algorithm's solution.
 */
struct AllocatedProject {
    int projectId = 0;
    std::string name;
    std::string sector;
    double unitCost = 0.0;
    double unitBenefit = 0.0;
    double fractionOrUnits = 0.0; // 0 or 1 for 0/1; 0..1 for fractional; 0..k for bounded
    double allocatedCost = 0.0;
    double achievedBenefit = 0.0;
    double roi = 0.0;
    bool divisible = false;
};

/**
 * @brief Single step trace entry for the frontend Algorithm Inspector.
 */
struct StepTrace {
    int stepIndex = 0;
    std::string action;   // e.g., "CONSIDER", "SELECT", "SKIP", "FRACTION", "PIVOT", "MERGE"
    std::string detail;
    double budgetRemaining = 0.0;
    double cumulativeBenefit = 0.0;
};

/**
 * @brief Compact snapshot of the 0/1 Knapsack DP table for visual inspection.
 */
struct DPTableSnapshot {
    std::vector<std::string> rowLabels;  // Project names ("0 (Base)", project 1, ...)
    std::vector<double> colBudgets;      // Sampled budget column values
    std::vector<std::vector<double>> values; // values[row][col]
    int fullRows = 0;
    int fullCols = 0;
    double unitStep = 1.0;
};

/**
 * @brief Result produced by a single optimization algorithm.
 */
struct AlgorithmResult {
    std::string algorithmId;    // e.g., "dp_01_bottom_up", "greedy_01", "greedy_fractional"
    std::string algorithmName;
    std::string category;       // "Dynamic Programming", "Greedy", "Constrained DP"
    std::string timeComplexity;
    std::string spaceComplexity;

    bool feasible = true;
    std::string feasibilityNote;

    double effectiveBudget = 0.0;
    double totalCostUsed = 0.0;
    double totalBenefit = 0.0;
    double budgetUtilizationPct = 0.0;
    double executionTimeUs = 0.0;
    std::uint64_t operationsCount = 0;

    std::vector<AllocatedProject> allocations;
    std::vector<StepTrace> steps;
    DPTableSnapshot dpTable; // Populated for DP algorithms when requested
};

/**
 * @brief Sorting benchmark entry comparing Merge Sort vs. Randomized QuickSort.
 */
struct SortingBenchmark {
    std::string criterion;
    std::string mergeSortComplexity = "O(n log n) worst-case";
    double mergeSortTimeUs = 0.0;
    std::uint64_t mergeSortComparisons = 0;
    std::uint64_t mergeSortWrites = 0;

    std::string quickSortComplexity = "O(n log n) expected (Las Vegas)";
    double quickSortTimeUs = 0.0;
    std::uint64_t quickSortComparisons = 0;
    std::uint64_t quickSortSwaps = 0;

    std::vector<int> rankedProjectIds;
    std::vector<StepTrace> trace;
};

/**
 * @brief One point on the Binary Search / Budget Sensitivity Curve.
 */
struct SensitivityPoint {
    double budget = 0.0;
    double dpBenefit = 0.0;
    double fractionalBenefit = 0.0;
    double greedy01Benefit = 0.0;
};

/**
 * @brief Result of Binary Search for the minimum budget meeting a target benefit.
 */
struct BinarySearchResult {
    double targetBenefit = 0.0;
    bool achievable = false;
    double minimumBudgetRequired = 0.0;
    double achievedBenefitAtMinBudget = 0.0;
    int iterations = 0;
    double executionTimeUs = 0.0;
    std::uint64_t operationsCount = 0;
    std::vector<StepTrace> searchSteps;
    std::vector<SensitivityPoint> sensitivityCurve;
};

/**
 * @brief Output of the Monte Carlo stress-test simulation on an allocation.
 */
struct MonteCarloResult {
    std::string targetAlgorithmId;
    int trials = 0;
    double nominalCost = 0.0;
    double nominalBenefit = 0.0;
    double budgetLimit = 0.0;

    double withinBudgetProbabilityPct = 0.0;
    double meanSimulatedCost = 0.0;
    double meanSimulatedBenefit = 0.0;
    double p5Benefit = 0.0;
    double p50Benefit = 0.0;
    double p95Benefit = 0.0;
    double maxObservedCost = 0.0;
    double expectedCostOverrunPct = 0.0;
    double executionTimeUs = 0.0;
    std::uint64_t operationsCount = 0;

    // Histogram buckets of simulated benefits (for chart display)
    std::vector<double> histogramBinEdges;
    std::vector<int> histogramCounts;
};

/**
 * @brief Output of Prim's or Kruskal's MST in Infrastructure Network Mode.
 */
struct MSTResult {
    bool enabled = false;
    bool connected = true;
    std::string algorithmUsed; // "Kruskal" or "Prim"
    double totalBaselineCost = 0.0;
    double remainingBudgetForProjects = 0.0;
    double executionTimeUs = 0.0;
    std::uint64_t operationsCount = 0;
    std::vector<int> edgeFromIds;
    std::vector<int> edgeToIds;
    std::vector<double> edgeCosts;
    std::vector<std::string> edgeLabels;
    std::vector<StepTrace> steps;
};

/**
 * @brief Empirical scaling data point demonstrating O(n * B) vs O(n log n).
 */
struct ScalingBenchmarkPoint {
    int numProjects = 0;
    int dpCapacityUnits = 0;
    double dpTimeUs = 0.0;
    std::uint64_t dpOps = 0;
    double greedyTimeUs = 0.0;
    std::uint64_t greedyOps = 0;
};

/**
 * @brief Full unified report returned by OptimizerEngine.
 */
struct ComparisonReport {
    double requestedBudget = 0.0;
    double effectiveProjectBudget = 0.0;
    double dpUnitStep = 1.0;

    // Greedy vs DP failure diagnostic
    double greedy01OptimalityGap = 0.0;
    double greedy01OptimalityGapPct = 0.0;
    std::string greedyFailureAnalysis;

    MSTResult mstResult;
    SortingBenchmark sortingBenchmark;
    std::vector<AlgorithmResult> algorithmResults;
    BinarySearchResult binarySearchResult;
    MonteCarloResult monteCarloDP;
    MonteCarloResult monteCarloGreedy;
    std::vector<ScalingBenchmarkPoint> scalingBenchmark;
    std::vector<std::string> warnings;
};

} // namespace bo

#endif // BUDGET_OPTIMIZER_MODELS_ALLOCATION_RESULT_HPP
