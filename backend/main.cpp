#include "engine/json_codec.hpp"
#include "engine/optimizer_engine.hpp"
#include "models/project.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {

bo::OptimizationInput buildDefaultDemoInput() {
    bo::OptimizationInput input;
    input.config.totalBudget = 100.0;
    input.config.budgetStep = 1.0;
    input.config.sortCriterion = bo::SortCriterion::ROI_DESC;
    input.config.sortAlgorithm = "merge_sort";
    input.config.includeTopDownDP = true;
    input.config.enforceConstraints = true;
    input.config.enableInfrastructureMST = true;
    input.config.mstAlgorithm = "kruskal";
    input.config.targetBenefitThreshold = 110.0;
    input.config.sensitivityPoints = 10;
    input.config.monteCarloTrials = 1000;
    input.config.costVolatilityPct = 15.0;
    input.config.benefitVolatilityPct = 10.0;
    input.config.randomSeed = 42;

    // Classic Greedy-fails-vs-DP scenario combined with real municipal sectors
    input.projects = {
        {1, "Mobile Vaccination Clinics", "Healthcare", 10.0, 22.0, false, 5, "Short-Term", 2, -1, ""},
        {2, "Regional Trauma Center", "Healthcare", 45.0, 68.0, false, 5, "Medium-Term", 1, -1, "hosp"},
        {3, "Community Health Hubs", "Healthcare", 35.0, 56.0, false, 4, "Medium-Term", 1, -1, "hosp"},
        {4, "STEM Lab Modernization", "Education", 20.0, 34.0, true, 4, "Short-Term", 2, -1, ""},
        {5, "Vocational Training Grants", "Education", 15.0, 24.0, true, 3, "Short-Term", 1, -1, ""},
        {6, "Metro Bus Rapid Transit", "Infrastructure", 40.0, 60.0, false, 5, "Long-Term", 1, -1, ""},
        {7, "Smart Traffic Grid", "Infrastructure", 25.0, 38.0, false, 4, "Medium-Term", 1, 6, ""},
        {8, "Municipal Water Telemetry", "Public Services", 18.0, 27.0, true, 4, "Short-Term", 1, -1, ""}
    };

    input.sectorConstraints = {
        {"Healthcare", 10.0, 60.0},
        {"Education", 10.0, 45.0},
        {"Infrastructure", 0.0, 70.0},
        {"Public Services", 0.0, 35.0}
    };

    input.infraNodes = {
        {1, "Central Hub", "Infrastructure"},
        {2, "North District", "Healthcare"},
        {3, "East Campus", "Education"},
        {4, "South Industrial", "Public Services"}
    };

    input.infraEdges = {
        {1, 2, 4.0, "Fiber Ring A"},
        {1, 3, 6.0, "Grid Link B"},
        {2, 3, 3.0, "Campus Spine"},
        {2, 4, 7.0, "South Trunk"},
        {3, 4, 5.0, "East-South Loop"}
    };

    return input;
}

void printDemoSummary(const bo::ComparisonReport& report) {
    std::cout << "====================================================================\n";
    std::cout << "  CSE 221 Financial Resource & Budget Allocation Optimizer (C++17)\n";
    std::cout << "====================================================================\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Requested Budget:         " << report.requestedBudget << "\n";
    if (report.mstResult.enabled) {
        std::cout << "MST (" << report.mstResult.algorithmUsed
                  << ") Baseline Cost: " << report.mstResult.totalBaselineCost << "\n";
    }
    std::cout << "Effective Project Budget: " << report.effectiveProjectBudget << "\n";
    std::cout << "DP Quantization Step:     " << report.dpUnitStep << "\n\n";

    std::cout << "--- Sorting Benchmark (" << report.sortingBenchmark.criterion << ") ---\n";
    std::cout << "  Merge Sort:           " << report.sortingBenchmark.mergeSortTimeUs
              << " us | Comps=" << report.sortingBenchmark.mergeSortComparisons
              << " | Writes=" << report.sortingBenchmark.mergeSortWrites << "\n";
    std::cout << "  Randomized QuickSort: " << report.sortingBenchmark.quickSortTimeUs
              << " us | Comps=" << report.sortingBenchmark.quickSortComparisons
              << " | Swaps=" << report.sortingBenchmark.quickSortSwaps << "\n\n";

    std::cout << "--- Algorithm Comparison ---\n";
    for (std::size_t i = 0; i < report.algorithmResults.size(); ++i) {
        const bo::AlgorithmResult& ar = report.algorithmResults[i];
        std::cout << "  [" << ar.algorithmName << "]\n"
                  << "    Feasible: " << (ar.feasible ? "YES" : "NO")
                  << " | Cost: " << ar.totalCostUsed
                  << " (" << ar.budgetUtilizationPct << "%)"
                  << " | Benefit: " << ar.totalBenefit
                  << " | Time: " << ar.executionTimeUs << " us"
                  << " | Ops: " << ar.operationsCount << "\n";
    }

    std::cout << "\n--- Greedy 0/1 vs. 0/1 DP Diagnostic ---\n";
    std::cout << "  " << report.greedyFailureAnalysis << "\n\n";

    std::cout << "--- Binary Search Sensitivity ---\n";
    std::cout << "  Target Benefit: " << report.binarySearchResult.targetBenefit
              << " | Achievable: " << (report.binarySearchResult.achievable ? "YES" : "NO")
              << " | Min Budget: " << report.binarySearchResult.minimumBudgetRequired
              << " (" << report.binarySearchResult.iterations << " iterations)\n\n";

    std::cout << "--- Monte Carlo Stress Test (" << report.monteCarloDP.trials << " trials) ---\n";
    std::cout << "  0/1 DP Within-Budget Prob: " << report.monteCarloDP.withinBudgetProbabilityPct
              << "% | P50 Benefit: " << report.monteCarloDP.p50Benefit
              << " | P5-P95: [" << report.monteCarloDP.p5Benefit << ", "
              << report.monteCarloDP.p95Benefit << "]\n";
    std::cout << "====================================================================\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string mode = "demo";
    std::string inputFile;
    std::string outputFile;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--mode" && i + 1 < argc) {
            mode = argv[++i];
        } else if (arg == "--input" && i + 1 < argc) {
            inputFile = argv[++i];
        } else if (arg == "--output" && i + 1 < argc) {
            outputFile = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: budget_optimizer [--mode demo|json-stdin|json-file] "
                         "[--input path] [--output path]\n";
            return 0;
        }
    }

    bo::OptimizerEngine engine;

    if (mode == "json-stdin") {
        std::ostringstream ss;
        ss << std::cin.rdbuf();
        const std::string jsonIn = ss.str();

        bo::OptimizationInput input;
        std::string err;
        if (!bo::parseOptimizationInputJson(jsonIn, input, err)) {
            std::cerr << "{\"error\":\"JSON parse error: " << err << "\"}\n";
            return 1;
        }
        const bo::ComparisonReport report = engine.run(input);
        std::cout << bo::serializeComparisonReportJson(report) << "\n";
        return 0;
    }

    if (mode == "json-file") {
        if (inputFile.empty()) {
            std::cerr << "Error: --input <file.json> is required for --mode json-file\n";
            return 1;
        }
        std::ifstream ifs(inputFile);
        if (!ifs) {
            std::cerr << "Error: could not open input file: " << inputFile << "\n";
            return 1;
        }
        std::ostringstream ss;
        ss << ifs.rdbuf();
        bo::OptimizationInput input;
        std::string err;
        if (!bo::parseOptimizationInputJson(ss.str(), input, err)) {
            std::cerr << "JSON parse error: " << err << "\n";
            return 1;
        }
        const std::string jsonOut = bo::serializeComparisonReportJson(engine.run(input));
        if (!outputFile.empty()) {
            std::ofstream ofs(outputFile);
            ofs << jsonOut << "\n";
        } else {
            std::cout << jsonOut << "\n";
        }
        return 0;
    }

    // Default: demo mode
    const bo::OptimizationInput demoInput = buildDefaultDemoInput();
    const bo::ComparisonReport report = engine.run(demoInput);
    printDemoSummary(report);
    return 0;
}
