#ifndef BUDGET_OPTIMIZER_ENGINE_OPTIMIZER_ENGINE_HPP
#define BUDGET_OPTIMIZER_ENGINE_OPTIMIZER_ENGINE_HPP

#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <vector>

namespace bo {

/**
 * @brief High-level orchestrator running all CSE 221 algorithms and benchmarks.
 */
class OptimizerEngine {
public:
    ComparisonReport run(const OptimizationInput& input) const;

    /**
     * @brief Generates empirical scaling data comparing O(n * B) 0/1 DP vs O(n log n) Greedy
     *        across increasing project counts and budget scales.
     */
    std::vector<ScalingBenchmarkPoint> runScalingBenchmark(
        const std::vector<Project>& baseProjects,
        double baseBudget,
        double unitStep,
        std::uint64_t seed
    ) const;
};

} // namespace bo

#endif // BUDGET_OPTIMIZER_ENGINE_OPTIMIZER_ENGINE_HPP
