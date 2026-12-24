#include "algorithms/monte_carlo.hpp"
#include "algorithms/prng.hpp"
#include "algorithms/sorting.hpp"
#include "engine/timer.hpp"

#include <cmath>

namespace bo {

MonteCarloResult runMonteCarloSimulation(
    const AlgorithmResult& allocationResult,
    double budgetLimit,
    int trials,
    double costVolatilityPct,
    double benefitVolatilityPct,
    std::uint64_t seed
) {
    MonteCarloResult res;
    res.targetAlgorithmId = allocationResult.algorithmId;
    res.trials = (trials > 0) ? trials : 500;
    res.nominalCost = allocationResult.totalCostUsed;
    res.nominalBenefit = allocationResult.totalBenefit;
    res.budgetLimit = budgetLimit;

    BenchmarkTimer timer;

    if (allocationResult.allocations.empty()) {
        res.withinBudgetProbabilityPct = 100.0;
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    Xorshift64PRNG rng(seed);
    const double costSigma = (costVolatilityPct / 100.0) * 0.5;
    const double benSigma = (benefitVolatilityPct / 100.0) * 0.5;
    // Slight positive skew (+20% of volatility) models real-world public project cost overruns
    const double costOverrunMean = (costVolatilityPct / 100.0) * 0.15;

    std::vector<double> simCosts;
    std::vector<double> simBenefits;
    simCosts.reserve(res.trials);
    simBenefits.reserve(res.trials);

    int withinCount = 0;
    double sumCost = 0.0;
    double sumBen = 0.0;
    double maxCost = 0.0;

    for (int t = 0; t < res.trials; ++t) {
        double trialCost = 0.0;
        double trialBen = 0.0;

        for (std::size_t i = 0; i < allocationResult.allocations.size(); ++i) {
            ++res.operationsCount;
            const AllocatedProject& ap = allocationResult.allocations[i];

            double cMult = 1.0 + costOverrunMean + costSigma * rng.nextStandardNormal();
            if (cMult < 0.5) cMult = 0.5;

            double bMult = 1.0 + benSigma * rng.nextStandardNormal();
            if (bMult < 0.1) bMult = 0.1;

            trialCost += ap.allocatedCost * cMult;
            trialBen += ap.achievedBenefit * bMult;
        }

        simCosts.push_back(trialCost);
        simBenefits.push_back(trialBen);
        sumCost += trialCost;
        sumBen += trialBen;
        if (trialCost > maxCost) {
            maxCost = trialCost;
        }
        if (trialCost <= budgetLimit + 1e-9) {
            ++withinCount;
        }
    }

    // Sort simulated benefits using our custom from-scratch Merge Sort
    mergeSortDoubles(simBenefits, res.operationsCount);

    const auto pctVal = [&](double q) -> double {
        const double idxD = q * static_cast<double>(simBenefits.size() - 1);
        int idx = static_cast<int>(std::llround(idxD));
        if (idx < 0) idx = 0;
        if (idx >= static_cast<int>(simBenefits.size())) {
            idx = static_cast<int>(simBenefits.size()) - 1;
        }
        return simBenefits[idx];
    };

    res.withinBudgetProbabilityPct =
        (static_cast<double>(withinCount) / static_cast<double>(res.trials)) * 100.0;
    res.meanSimulatedCost = sumCost / static_cast<double>(res.trials);
    res.meanSimulatedBenefit = sumBen / static_cast<double>(res.trials);
    res.p5Benefit = pctVal(0.05);
    res.p50Benefit = pctVal(0.50);
    res.p95Benefit = pctVal(0.95);
    res.maxObservedCost = maxCost;
    res.expectedCostOverrunPct = (res.nominalCost > 1e-9)
        ? ((res.meanSimulatedCost - res.nominalCost) / res.nominalCost) * 100.0
        : 0.0;

    // Build 10-bin histogram of simulated benefits
    const int numBins = 10;
    const double minB = simBenefits.front();
    const double maxB = simBenefits.back();
    const double span = (maxB - minB > 1e-9) ? (maxB - minB) : 1.0;
    const double binW = span / static_cast<double>(numBins);

    res.histogramCounts.assign(numBins, 0);
    for (int k = 0; k <= numBins; ++k) {
        res.histogramBinEdges.push_back(minB + static_cast<double>(k) * binW);
    }
    for (std::size_t i = 0; i < simBenefits.size(); ++i) {
        int b = static_cast<int>((simBenefits[i] - minB) / binW);
        if (b < 0) b = 0;
        if (b >= numBins) b = numBins - 1;
        ++res.histogramCounts[b];
    }

    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

} // namespace bo
