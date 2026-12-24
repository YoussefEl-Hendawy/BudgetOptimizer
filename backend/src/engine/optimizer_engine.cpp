#include "engine/optimizer_engine.hpp"
#include "algorithms/binary_search.hpp"
#include "algorithms/dp_knapsack.hpp"
#include "algorithms/greedy_allocator.hpp"
#include "algorithms/monte_carlo.hpp"
#include "algorithms/mst.hpp"
#include "algorithms/prng.hpp"
#include "algorithms/sorting.hpp"

#include <sstream>

namespace bo {

ComparisonReport OptimizerEngine::run(const OptimizationInput& input) const {
    ComparisonReport report;
    report.requestedBudget = input.config.totalBudget;

    double effectiveBudget = input.config.totalBudget;

    // 1. Optional Infrastructure Network Mode (Prim's or Kruskal's MST)
    if (input.config.enableInfrastructureMST && !input.infraNodes.empty()) {
        report.mstResult = solveInfrastructureMST(
            input.infraNodes,
            input.infraEdges,
            input.config.totalBudget,
            input.config.mstAlgorithm
        );
        if (!report.mstResult.connected) {
            report.warnings.push_back(
                "Infrastructure graph is disconnected; MST spans only reachable hubs."
            );
        }
        if (report.mstResult.totalBaselineCost > input.config.totalBudget) {
            report.warnings.push_back(
                "Baseline MST infrastructure cost exceeds total budget; remaining project budget is 0."
            );
        }
        effectiveBudget = report.mstResult.remainingBudgetForProjects;
    } else {
        report.mstResult.enabled = false;
        report.mstResult.remainingBudgetForProjects = effectiveBudget;
    }

    report.effectiveProjectBudget = effectiveBudget;
    report.dpUnitStep = computeEffectiveUnitStep(effectiveBudget, input.config.budgetStep, 2500);

    // 2. Sorting Benchmark (Custom Merge Sort vs Las Vegas Randomized QuickSort)
    report.sortingBenchmark = benchmarkSorters(
        input.projects,
        input.config.sortCriterion,
        input.config.randomSeed
    );

    // 3. Core Optimization Algorithms
    const AlgorithmResult dpBottomUp = solveZeroOneBottomUp(
        input.projects,
        effectiveBudget,
        report.dpUnitStep
    );
    report.algorithmResults.push_back(dpBottomUp);

    if (input.config.includeTopDownDP) {
        report.algorithmResults.push_back(
            solveZeroOneTopDown(input.projects, effectiveBudget, report.dpUnitStep)
        );
    }

    const AlgorithmResult boundedConstrained = solveBoundedAndConstrainedDP(
        input.projects,
        input.sectorConstraints,
        effectiveBudget,
        report.dpUnitStep,
        input.config.enforceConstraints
    );
    report.algorithmResults.push_back(boundedConstrained);

    const AlgorithmResult fractional = solveFractionalGreedy(
        input.projects,
        effectiveBudget,
        input.config.sortAlgorithm,
        input.config.randomSeed
    );
    report.algorithmResults.push_back(fractional);

    const AlgorithmResult greedy01 = solveGreedy01Heuristic(
        input.projects,
        effectiveBudget,
        input.config.sortCriterion,
        input.config.sortAlgorithm,
        input.config.randomSeed
    );
    report.algorithmResults.push_back(greedy01);

    // 4. Greedy vs DP Failure Analysis
    report.greedy01OptimalityGap = dpBottomUp.totalBenefit - greedy01.totalBenefit;
    if (report.greedy01OptimalityGap < 0.0) {
        report.greedy01OptimalityGap = 0.0;
    }
    report.greedy01OptimalityGapPct = (dpBottomUp.totalBenefit > 1e-9)
        ? (report.greedy01OptimalityGap / dpBottomUp.totalBenefit) * 100.0
        : 0.0;
    report.greedyFailureAnalysis = explainGreedyVsDPGap(dpBottomUp, greedy01);

    // 5. Binary Search Budget Sensitivity Analysis
    const double targetBen = (input.config.targetBenefitThreshold > 0.0)
        ? input.config.targetBenefitThreshold
        : (dpBottomUp.totalBenefit * 0.75);

    report.binarySearchResult = analyzeBudgetSensitivity(
        input.projects,
        effectiveBudget,
        report.dpUnitStep,
        targetBen,
        input.config.sensitivityPoints,
        input.config.sortAlgorithm,
        input.config.randomSeed
    );

    // 6. Monte Carlo Reliability Stress-Test (on DP and Greedy 0/1)
    report.monteCarloDP = runMonteCarloSimulation(
        dpBottomUp,
        effectiveBudget,
        input.config.monteCarloTrials,
        input.config.costVolatilityPct,
        input.config.benefitVolatilityPct,
        input.config.randomSeed
    );
    report.monteCarloGreedy = runMonteCarloSimulation(
        greedy01,
        effectiveBudget,
        input.config.monteCarloTrials,
        input.config.costVolatilityPct,
        input.config.benefitVolatilityPct,
        input.config.randomSeed + 101
    );

    // 7. Empirical Complexity Scaling Benchmark (O(n * B) vs O(n log n))
    report.scalingBenchmark = runScalingBenchmark(
        input.projects,
        effectiveBudget,
        report.dpUnitStep,
        input.config.randomSeed
    );

    return report;
}

std::vector<ScalingBenchmarkPoint> OptimizerEngine::runScalingBenchmark(
    const std::vector<Project>& baseProjects,
    double baseBudget,
    double unitStep,
    std::uint64_t seed
) const {
    std::vector<ScalingBenchmarkPoint> points;
    const int sizes[] = {5, 10, 20, 40, 80};
    Xorshift64PRNG rng(seed + 777);

    const double benchBudget = (baseBudget > 10.0) ? baseBudget : 100.0;
    const double benchStep = computeEffectiveUnitStep(benchBudget, unitStep, 800);

    for (int sIdx = 0; sIdx < 5; ++sIdx) {
        const int n = sizes[sIdx];
        std::vector<Project> synth;
        synth.reserve(n);
        for (int i = 0; i < n; ++i) {
            if (!baseProjects.empty() && i < static_cast<int>(baseProjects.size())) {
                synth.push_back(baseProjects[i]);
            } else {
                Project p;
                p.id = i + 1;
                p.name = "Bench-" + std::to_string(i + 1);
                p.sector = "Benchmark";
                p.cost = (benchBudget * (0.08 + 0.25 * rng.nextDouble01()));
                p.expectedBenefit = p.cost * (0.8 + 1.8 * rng.nextDouble01());
                synth.push_back(p);
            }
        }

        // Scale budget mildly with n to clearly expose O(n * B) growth vs O(n log n)
        const double scaledBudget = benchBudget * (1.0 + 0.25 * static_cast<double>(sIdx));
        const AlgorithmResult dpRes = solveZeroOneBottomUp(synth, scaledBudget, benchStep);
        const AlgorithmResult grRes = solveGreedy01Heuristic(
            synth, scaledBudget, SortCriterion::ROI_DESC, "merge_sort", seed
        );

        ScalingBenchmarkPoint pt;
        pt.numProjects = n;
        pt.dpCapacityUnits = static_cast<int>(scaledBudget / benchStep);
        pt.dpTimeUs = dpRes.executionTimeUs;
        pt.dpOps = dpRes.operationsCount;
        pt.greedyTimeUs = grRes.executionTimeUs;
        pt.greedyOps = grRes.operationsCount;
        points.push_back(pt);
    }

    return points;
}

} // namespace bo
