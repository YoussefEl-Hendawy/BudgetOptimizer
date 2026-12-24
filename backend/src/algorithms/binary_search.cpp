#include "algorithms/binary_search.hpp"
#include "algorithms/greedy_allocator.hpp"
#include "engine/timer.hpp"

#include <cmath>
#include <sstream>

namespace bo {

namespace {

int toCapFloor(double amount, double step) {
    if (amount <= 0.0 || step <= 0.0) return 0;
    return static_cast<int>(std::floor((amount / step) + 1e-9));
}

int toWCeil(double cost, double step) {
    if (cost <= 0.0 || step <= 0.0) return 0;
    return static_cast<int>(std::ceil((cost / step) - 1e-9));
}

} // namespace

BinarySearchResult analyzeBudgetSensitivity(
    const std::vector<Project>& projects,
    double maxBudget,
    double unitStep,
    double targetBenefit,
    int numCurvePoints,
    const std::string& sortAlgorithm,
    std::uint64_t seed
) {
    BinarySearchResult res;
    res.targetBenefit = targetBenefit;

    BenchmarkTimer timer;

    const int n = static_cast<int>(projects.size());
    const int B = toCapFloor(maxBudget, unitStep);

    if (n == 0 || B <= 0) {
        res.achievable = (targetBenefit <= 0.0);
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    // 1D space-optimized 0/1 DP table up to maxBudget gives exact optimal benefit
    // for EVERY capacity b in [0..B], preserving monotonicity f(0) <= f(1) <= ... <= f(B).
    std::vector<double> dpRow(B + 1, 0.0);
    for (int i = 0; i < n; ++i) {
        const int w = toWCeil(projects[i].cost, unitStep);
        const double v = projects[i].expectedBenefit;
        for (int b = B; b >= w; --b) {
            ++res.operationsCount;
            const double cand = dpRow[b - w] + v;
            if (cand > dpRow[b]) {
                dpRow[b] = cand;
            }
        }
    }

    if (dpRow[B] + 1e-9 < targetBenefit) {
        res.achievable = false;
        res.minimumBudgetRequired = maxBudget;
        res.achievedBenefitAtMinBudget = dpRow[B];
    } else {
        // Binary search on monotonic capacity array dpRow[0..B]
        int low = 0;
        int high = B;
        int answerIdx = B;

        while (low <= high) {
            ++res.iterations;
            ++res.operationsCount;
            const int mid = low + (high - low) / 2;
            const double midBudget = static_cast<double>(mid) * unitStep;
            const double midBenefit = dpRow[mid];

            StepTrace st;
            st.stepIndex = res.iterations;
            st.budgetRemaining = midBudget;
            st.cumulativeBenefit = midBenefit;

            if (midBenefit + 1e-9 >= targetBenefit) {
                answerIdx = mid;
                high = mid - 1;
                st.action = "BS_FEASIBLE";
                std::ostringstream oss;
                oss << "Probe [" << low << ".." << (high + 1) << "] mid=" << mid
                    << " (Budget=" << midBudget << ") yields Benefit=" << midBenefit
                    << " >= Target(" << targetBenefit << ") -> shrink upper bound.";
                st.detail = oss.str();
            } else {
                low = mid + 1;
                st.action = "BS_TOO_LOW";
                std::ostringstream oss;
                oss << "Probe [" << (low - 1) << ".." << high << "] mid=" << mid
                    << " (Budget=" << midBudget << ") yields Benefit=" << midBenefit
                    << " < Target(" << targetBenefit << ") -> raise lower bound.";
                st.detail = oss.str();
            }
            res.searchSteps.push_back(st);
        }

        res.achievable = true;
        res.minimumBudgetRequired = static_cast<double>(answerIdx) * unitStep;
        res.achievedBenefitAtMinBudget = dpRow[answerIdx];
    }

    // Build sensitivity curve across [0 .. maxBudget]
    const int pts = (numCurvePoints >= 2) ? numCurvePoints : 10;
    for (int k = 0; k < pts; ++k) {
        const double ratio = static_cast<double>(k) / static_cast<double>(pts - 1);
        const double bVal = maxBudget * ratio;
        int bIdx = toCapFloor(bVal, unitStep);
        if (bIdx > B) bIdx = B;

        SensitivityPoint sp;
        sp.budget = bVal;
        sp.dpBenefit = dpRow[bIdx];

        const AlgorithmResult frac = solveFractionalGreedy(projects, bVal, sortAlgorithm, seed);
        const AlgorithmResult gr01 = solveGreedy01Heuristic(
            projects, bVal, SortCriterion::ROI_DESC, sortAlgorithm, seed
        );
        sp.fractionalBenefit = frac.totalBenefit;
        sp.greedy01Benefit = gr01.totalBenefit;
        res.sensitivityCurve.push_back(sp);
    }

    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

} // namespace bo
