#ifndef BUDGET_OPTIMIZER_MODELS_PROJECT_HPP
#define BUDGET_OPTIMIZER_MODELS_PROJECT_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace bo {

/**
 * @brief Represents a candidate project or public initiative competing for budget.
 */
struct Project {
    int id = 0;
    std::string name;
    std::string sector;
    double cost = 0.0;             // Required investment (in currency units, e.g., $M or $K)
    double expectedBenefit = 0.0;  // Quantified societal/economic benefit score
    bool divisible = false;        // false => strictly 0/1 indivisible; true => fractional allowed
    int priority = 3;              // 1 (lowest) to 5 (critical)
    std::string timeframe = "Medium-Term";
    int maxUnits = 1;              // >1 enables multi-unit / bounded knapsack scaling
    int dependsOnId = -1;          // -1 if independent; otherwise requires project with this id
    std::string mutexGroup;        // Non-empty => at most one project in this group can be chosen

    double benefitToCostRatio() const {
        if (cost <= 1e-9) {
            return expectedBenefit > 0.0 ? 1e12 : 0.0;
        }
        return expectedBenefit / cost;
    }
};

/**
 * @brief Minimum and maximum budget constraints for a specific sector.
 */
struct SectorConstraint {
    std::string sector;
    double minBudget = 0.0;
    double maxBudget = 1e12;
};

/**
 * @brief Node in the optional Infrastructure Network graph (for Prim's / Kruskal's MST).
 */
struct InfrastructureNode {
    int id = 0;
    std::string name;
    std::string sector;
};

/**
 * @brief Undirected weighted connection between two regional hubs/projects.
 */
struct InfrastructureEdge {
    int fromId = 0;
    int toId = 0;
    double cost = 0.0;
    std::string label;
};

/**
 * @brief Sorting criteria supported by custom Merge Sort and Randomized QuickSort.
 */
enum class SortCriterion {
    ROI_DESC,
    BENEFIT_DESC,
    COST_ASC,
    PRIORITY_DESC
};

/**
 * @brief Configuration controlling an entire multi-algorithm optimization run.
 */
struct OptimizationConfig {
    double totalBudget = 100.0;
    double budgetStep = 1.0; // Quantization unit for DP capacity table (0 => auto-scale)
    SortCriterion sortCriterion = SortCriterion::ROI_DESC;
    std::string sortAlgorithm = "merge_sort"; // "merge_sort" or "randomized_quicksort"
    bool includeTopDownDP = true;
    bool enforceConstraints = true;

    // Optional Graph / MST Infrastructure Mode
    bool enableInfrastructureMST = false;
    std::string mstAlgorithm = "kruskal"; // "kruskal" or "prim"

    // Binary Search Sensitivity Analysis
    double targetBenefitThreshold = 0.0; // If <= 0, defaults to 75% of 0/1 DP optimal benefit
    int sensitivityPoints = 10;

    // Monte Carlo Stress-Test Simulation
    int monteCarloTrials = 1000;
    double costVolatilityPct = 15.0;    // +/- % random fluctuation (skewed toward overruns)
    double benefitVolatilityPct = 10.0; // +/- % random fluctuation in realized benefit
    std::uint64_t randomSeed = 42;
};

/**
 * @brief Complete input bundle passed to OptimizerEngine.
 */
struct OptimizationInput {
    OptimizationConfig config;
    std::vector<Project> projects;
    std::vector<SectorConstraint> sectorConstraints;
    std::vector<InfrastructureNode> infraNodes;
    std::vector<InfrastructureEdge> infraEdges;
};

} // namespace bo

#endif // BUDGET_OPTIMIZER_MODELS_PROJECT_HPP
