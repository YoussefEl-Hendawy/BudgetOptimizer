#include "algorithms/greedy_allocator.hpp"
#include "algorithms/prng.hpp"
#include "algorithms/sorting.hpp"
#include "engine/timer.hpp"

#include <cmath>
#include <sstream>

namespace bo {

namespace {

SortMetrics sortProjectsWithChoice(
    std::vector<Project>& items,
    SortCriterion criterion,
    const std::string& sortAlgorithm,
    std::uint64_t seed
) {
    if (sortAlgorithm == "randomized_quicksort") {
        Xorshift64PRNG rng(seed);
        return randomizedQuickSortProjects(items, criterion, rng, false);
    }
    return mergeSortProjects(items, criterion, false);
}

} // namespace

AlgorithmResult solveFractionalGreedy(
    const std::vector<Project>& projects,
    double effectiveBudget,
    const std::string& sortAlgorithm,
    std::uint64_t seed
) {
    AlgorithmResult res;
    res.algorithmId = "greedy_fractional";
    res.algorithmName = "Fractional Budget Allocation (Greedy ROI)";
    res.category = "Greedy (Optimal Fractional)";
    res.timeComplexity = "O(n log n)";
    res.spaceComplexity = "O(n)";
    res.effectiveBudget = effectiveBudget > 0.0 ? effectiveBudget : 0.0;

    BenchmarkTimer timer;

    if (projects.empty() || res.effectiveBudget <= 1e-9) {
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    std::vector<Project> sorted = projects;
    const SortMetrics sMetrics = sortProjectsWithChoice(
        sorted, SortCriterion::ROI_DESC, sortAlgorithm, seed
    );
    res.operationsCount += sMetrics.comparisons + sMetrics.movesOrSwaps;

    double remaining = res.effectiveBudget;
    double totalBen = 0.0;
    double totalUsed = 0.0;
    int stepIdx = 0;

    for (std::size_t i = 0; i < sorted.size(); ++i) {
        ++res.operationsCount;
        const Project& p = sorted[i];

        if (remaining <= 1e-9) {
            StepTrace st;
            st.stepIndex = ++stepIdx;
            st.action = "SKIP_NO_BUDGET";
            st.detail = "Budget exhausted; skipped '" + p.name + "'.";
            st.budgetRemaining = 0.0;
            st.cumulativeBenefit = totalBen;
            res.steps.push_back(st);
            continue;
        }

        if (p.cost <= remaining + 1e-9) {
            AllocatedProject ap;
            ap.projectId = p.id;
            ap.name = p.name;
            ap.sector = p.sector;
            ap.unitCost = p.cost;
            ap.unitBenefit = p.expectedBenefit;
            ap.fractionOrUnits = 1.0;
            ap.allocatedCost = p.cost;
            ap.achievedBenefit = p.expectedBenefit;
            ap.roi = p.benefitToCostRatio();
            ap.divisible = p.divisible;
            res.allocations.push_back(ap);

            remaining -= p.cost;
            if (remaining < 0.0) remaining = 0.0;
            totalUsed += p.cost;
            totalBen += p.expectedBenefit;

            StepTrace st;
            st.stepIndex = ++stepIdx;
            st.action = "SELECT_FULL";
            std::ostringstream oss;
            oss << "Selected 100% of '" << p.name << "' (ROI=" << ap.roi
                << ", Cost=" << p.cost << ", Benefit=" << p.expectedBenefit << ").";
            st.detail = oss.str();
            st.budgetRemaining = remaining;
            st.cumulativeBenefit = totalBen;
            res.steps.push_back(st);
        } else {
            const double frac = remaining / p.cost;
            const double fracCost = remaining;
            const double fracBen = p.expectedBenefit * frac;

            AllocatedProject ap;
            ap.projectId = p.id;
            ap.name = p.name;
            ap.sector = p.sector;
            ap.unitCost = p.cost;
            ap.unitBenefit = p.expectedBenefit;
            ap.fractionOrUnits = frac;
            ap.allocatedCost = fracCost;
            ap.achievedBenefit = fracBen;
            ap.roi = p.benefitToCostRatio();
            ap.divisible = p.divisible;
            res.allocations.push_back(ap);

            totalUsed += fracCost;
            totalBen += fracBen;
            remaining = 0.0;

            StepTrace st;
            st.stepIndex = ++stepIdx;
            st.action = "SELECT_FRACTION";
            std::ostringstream oss;
            oss << "Partially funded '" << p.name << "' at " << (frac * 100.0)
                << "% (Cost=" << fracCost << ", Benefit=" << fracBen << ")"
                << (p.divisible ? " [Divisible]." : " [Continuous relaxation].");
            st.detail = oss.str();
            st.budgetRemaining = 0.0;
            st.cumulativeBenefit = totalBen;
            res.steps.push_back(st);
        }
    }

    res.totalCostUsed = totalUsed;
    res.totalBenefit = totalBen;
    res.budgetUtilizationPct =
        (res.effectiveBudget > 1e-9) ? (totalUsed / res.effectiveBudget) * 100.0 : 0.0;
    res.feasibilityNote =
        "Provably optimal upper bound when projects allow continuous partial funding.";
    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

AlgorithmResult solveGreedy01Heuristic(
    const std::vector<Project>& projects,
    double effectiveBudget,
    SortCriterion criterion,
    const std::string& sortAlgorithm,
    std::uint64_t seed
) {
    AlgorithmResult res;
    res.algorithmId = "greedy_01";
    res.algorithmName = "Greedy 0/1 Heuristic (No Backtracking)";
    res.category = "Greedy Heuristic";
    res.timeComplexity = "O(n log n)";
    res.spaceComplexity = "O(n)";
    res.effectiveBudget = effectiveBudget > 0.0 ? effectiveBudget : 0.0;

    BenchmarkTimer timer;

    if (projects.empty() || res.effectiveBudget <= 1e-9) {
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    std::vector<Project> sorted = projects;
    const SortMetrics sMetrics = sortProjectsWithChoice(sorted, criterion, sortAlgorithm, seed);
    res.operationsCount += sMetrics.comparisons + sMetrics.movesOrSwaps;

    double remaining = res.effectiveBudget;
    double totalBen = 0.0;
    double totalUsed = 0.0;
    int stepIdx = 0;

    for (std::size_t i = 0; i < sorted.size(); ++i) {
        ++res.operationsCount;
        const Project& p = sorted[i];

        StepTrace st;
        st.stepIndex = ++stepIdx;

        if (p.cost <= remaining + 1e-9) {
            AllocatedProject ap;
            ap.projectId = p.id;
            ap.name = p.name;
            ap.sector = p.sector;
            ap.unitCost = p.cost;
            ap.unitBenefit = p.expectedBenefit;
            ap.fractionOrUnits = 1.0;
            ap.allocatedCost = p.cost;
            ap.achievedBenefit = p.expectedBenefit;
            ap.roi = p.benefitToCostRatio();
            ap.divisible = p.divisible;
            res.allocations.push_back(ap);

            remaining -= p.cost;
            if (remaining < 0.0) remaining = 0.0;
            totalUsed += p.cost;
            totalBen += p.expectedBenefit;

            st.action = "GREEDY_PICK";
            std::ostringstream oss;
            oss << "Greedily picked '" << p.name << "' (ROI=" << ap.roi
                << ", Cost=" << p.cost << ", Benefit=" << p.expectedBenefit << ").";
            st.detail = oss.str();
        } else {
            st.action = "GREEDY_SKIP";
            std::ostringstream oss;
            oss << "Skipped '" << p.name << "' (Cost=" << p.cost
                << " > Remaining=" << remaining << ").";
            st.detail = oss.str();
        }
        st.budgetRemaining = remaining;
        st.cumulativeBenefit = totalBen;
        res.steps.push_back(st);
    }

    res.totalCostUsed = totalUsed;
    res.totalBenefit = totalBen;
    res.budgetUtilizationPct =
        (res.effectiveBudget > 1e-9) ? (totalUsed / res.effectiveBudget) * 100.0 : 0.0;
    res.feasibilityNote =
        "Fast O(n log n) heuristic on 0/1 projects; not guaranteed to achieve optimal benefit.";
    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

std::string explainGreedyVsDPGap(
    const AlgorithmResult& dpResult,
    const AlgorithmResult& greedyResult
) {
    const double gap = dpResult.totalBenefit - greedyResult.totalBenefit;
    std::ostringstream oss;
    if (gap <= 1e-6) {
        oss << "On this dataset, the Greedy 0/1 heuristic matched the 0/1 DP optimum ("
            << dpResult.totalBenefit << " benefit). Try introducing an indivisible project with high "
            << "ROI whose cost leaves unused slack budget, or two moderate-ROI projects that together "
            << "fill the budget better than one top-ROI project.";
        return oss.str();
    }

    const double gapPct = (dpResult.totalBenefit > 1e-9)
        ? (gap / dpResult.totalBenefit) * 100.0
        : 0.0;

    oss << "Greedy 0/1 failed to reach optimality by " << gap << " benefit points ("
        << gapPct << "% suboptimal). Greedy committed early to top-ranked individual items "
        << "using " << greedyResult.totalCostUsed << " of " << greedyResult.effectiveBudget
        << " budget (" << greedyResult.budgetUtilizationPct << "% utilized), leaving leftover slack "
        << "that could not fund remaining whole projects. 0/1 Knapsack DP evaluated combinations across "
        << "capacities to achieve " << dpResult.totalBenefit << " benefit ("
        << dpResult.budgetUtilizationPct << "% budget utilized).";
    return oss.str();
}

} // namespace bo
