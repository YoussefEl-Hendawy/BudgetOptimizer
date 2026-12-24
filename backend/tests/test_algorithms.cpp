#include "algorithms/binary_search.hpp"
#include "algorithms/dp_knapsack.hpp"
#include "algorithms/greedy_allocator.hpp"
#include "algorithms/monte_carlo.hpp"
#include "algorithms/mst.hpp"
#include "algorithms/prng.hpp"
#include "algorithms/sorting.hpp"
#include "engine/json_codec.hpp"
#include "engine/optimizer_engine.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "CHECK FAILED: " << #cond << " at line " << __LINE__    \
                      << "\n";                                                   \
            std::exit(1);                                                        \
        }                                                                        \
    } while (0)

namespace {

bool approxEq(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) <= eps;
}

void testSortingAlgorithms() {
    std::vector<bo::Project> projects = {
        {1, "Alpha", "Health", 20.0, 30.0, false, 2, "Short", 1, -1, ""},  // ROI 1.5
        {2, "Beta", "Edu", 10.0, 25.0, false, 5, "Short", 1, -1, ""},      // ROI 2.5
        {3, "Gamma", "Infra", 50.0, 50.0, false, 1, "Long", 1, -1, ""},    // ROI 1.0
        {4, "Delta", "Health", 15.0, 30.0, false, 4, "Med", 1, -1, ""},    // ROI 2.0
        {5, "Epsilon", "Edu", 10.0, 5.0, false, 3, "Short", 1, -1, ""}     // ROI 0.5
    };

    std::vector<bo::Project> mergeArr = projects;
    bo::mergeSortProjects(mergeArr, bo::SortCriterion::ROI_DESC, true);
    CHECK(mergeArr[0].id == 2);
    CHECK(mergeArr[1].id == 4);
    CHECK(mergeArr[2].id == 1);
    CHECK(mergeArr[3].id == 3);
    CHECK(mergeArr[4].id == 5);

    std::vector<bo::Project> quickArr = projects;
    bo::Xorshift64PRNG rng(12345);
    bo::randomizedQuickSortProjects(quickArr, bo::SortCriterion::ROI_DESC, rng, true);
    for (std::size_t i = 0; i < projects.size(); ++i) {
        CHECK(quickArr[i].id == mergeArr[i].id);
    }

    // Test double merge sort
    std::vector<double> vals = {9.5, 2.1, 7.3, 1.0, 4.4};
    std::uint64_t ops = 0;
    bo::mergeSortDoubles(vals, ops);
    CHECK(approxEq(vals[0], 1.0));
    CHECK(approxEq(vals[4], 9.5));

    std::cout << "[PASS] testSortingAlgorithms\n";
}

void testZeroOneDPvsGreedyFailure() {
    // Classic counterexample where Greedy 0/1 fails while 0/1 DP succeeds:
    // Budget = 50
    // Item A: Cost 10, Benefit 60 (ROI = 6.0) -> Greedy takes A (rem=40)
    // Item B: Cost 20, Benefit 100 (ROI = 5.0) -> Greedy takes B (rem=20)
    // Item C: Cost 30, Benefit 120 (ROI = 4.0) -> Greedy skips C! Total Greedy = 160
    // Optimal 0/1 DP takes B + C: Cost 50, Benefit = 220!
    // Wait: if Budget = 50, A(10,60), B(20,100), C(30,120) -> A+B=160 vs B+C=220!
    std::vector<bo::Project> projects = {
        {1, "Item A", "S1", 10.0, 60.0, false, 3, "Short", 1, -1, ""},
        {2, "Item B", "S1", 20.0, 100.0, false, 3, "Short", 1, -1, ""},
        {3, "Item C", "S2", 30.0, 120.0, false, 3, "Short", 1, -1, ""}
    };

    const bo::AlgorithmResult dpBottom = bo::solveZeroOneBottomUp(projects, 50.0, 1.0);
    const bo::AlgorithmResult dpTop = bo::solveZeroOneTopDown(projects, 50.0, 1.0);
    const bo::AlgorithmResult greedy01 = bo::solveGreedy01Heuristic(
        projects, 50.0, bo::SortCriterion::ROI_DESC, "merge_sort", 42
    );
    const bo::AlgorithmResult fractional = bo::solveFractionalGreedy(
        projects, 50.0, "randomized_quicksort", 42
    );

    CHECK(approxEq(dpBottom.totalBenefit, 220.0));
    CHECK(approxEq(dpTop.totalBenefit, 220.0));
    CHECK(approxEq(greedy01.totalBenefit, 160.0));
    // Fractional takes A(10->60) + B(20->100) + 2/3 of C(20->80) = 240.0
    CHECK(approxEq(fractional.totalBenefit, 240.0));
    CHECK(dpBottom.totalBenefit > greedy01.totalBenefit);

    std::cout << "[PASS] testZeroOneDPvsGreedyFailure\n";
}

void testBoundedAndConstrainedDP() {
    // Test sector min/max, mutex group, dependency, and multi-unit bounded items
    std::vector<bo::Project> projects = {
        // Healthcare: maxUnits=3, Cost=10, Benefit=25 -> 2 units cost 20, ben 50
        {1, "Clinic", "Healthcare", 10.0, 25.0, false, 5, "Short", 3, -1, ""},
        // Education mutex group "school": choose at most 1
        {2, "Small School", "Education", 15.0, 30.0, false, 4, "Med", 1, -1, "school"},
        {3, "Mega Campus", "Education", 25.0, 48.0, false, 4, "Long", 1, -1, "school"},
        // Infra: Item 5 depends on Item 4
        {4, "Power Grid", "Infra", 10.0, 15.0, false, 5, "Short", 1, -1, ""},
        {5, "EV Chargers", "Infra", 10.0, 35.0, false, 4, "Med", 1, 4, ""}
    };

    std::vector<bo::SectorConstraint> constraints = {
        {"Healthcare", 10.0, 20.0},
        {"Education", 15.0, 30.0},
        {"Infra", 0.0, 30.0}
    };

    const bo::AlgorithmResult res = bo::solveBoundedAndConstrainedDP(
        projects, constraints, 55.0, 1.0, true
    );
    CHECK(res.feasible);
    CHECK(res.totalCostUsed <= 55.0 + 1e-6);

    // Check mutex constraint ("school"): at most 1 of {2, 3}
    int schoolCount = 0;
    bool has4 = false;
    bool has5 = false;
    double healthCost = 0.0;
    double eduCost = 0.0;
    for (std::size_t i = 0; i < res.allocations.size(); ++i) {
        const bo::AllocatedProject& ap = res.allocations[i];
        if (ap.projectId == 2 || ap.projectId == 3) ++schoolCount;
        if (ap.projectId == 4) has4 = true;
        if (ap.projectId == 5) has5 = true;
        if (ap.sector == "Healthcare") healthCost += ap.allocatedCost;
        if (ap.sector == "Education") eduCost += ap.allocatedCost;
    }
    CHECK(schoolCount <= 1);
    if (has5) CHECK(has4); // Dependency enforced!
    CHECK(healthCost >= 10.0 - 1e-6 && healthCost <= 20.0 + 1e-6);
    CHECK(eduCost >= 15.0 - 1e-6 && eduCost <= 30.0 + 1e-6);

    std::cout << "[PASS] testBoundedAndConstrainedDP\n";
}

void testBinarySearchAndMonteCarlo() {
    std::vector<bo::Project> projects = {
        {1, "P1", "S1", 10.0, 20.0, false, 3, "Short", 1, -1, ""},
        {2, "P2", "S1", 20.0, 50.0, false, 3, "Short", 1, -1, ""},
        {3, "P3", "S2", 30.0, 60.0, false, 3, "Short", 1, -1, ""}
    };

    const bo::BinarySearchResult bs = bo::analyzeBudgetSensitivity(
        projects, 60.0, 1.0, 70.0, 7, "merge_sort", 42
    );
    CHECK(bs.achievable);
    // P1 + P2 = Cost 30, Benefit 70!
    CHECK(approxEq(bs.minimumBudgetRequired, 30.0));
    CHECK(bs.achievedBenefitAtMinBudget >= 70.0 - 1e-6);
    CHECK(bs.sensitivityCurve.size() == 7);

    const bo::AlgorithmResult dpRes = bo::solveZeroOneBottomUp(projects, 50.0, 1.0);
    const bo::MonteCarloResult mc = bo::runMonteCarloSimulation(
        dpRes, 50.0, 500, 15.0, 10.0, 42
    );
    CHECK(mc.trials == 500);
    CHECK(mc.p5Benefit <= mc.p50Benefit + 1e-6);
    CHECK(mc.p50Benefit <= mc.p95Benefit + 1e-6);
    CHECK(mc.histogramCounts.size() == 10);

    std::cout << "[PASS] testBinarySearchAndMonteCarlo\n";
}

void testMSTKruskalAndPrim() {
    std::vector<bo::InfrastructureNode> nodes = {
        {1, "Hub1", "Infra"},
        {2, "Hub2", "Infra"},
        {3, "Hub3", "Infra"},
        {4, "Hub4", "Infra"}
    };
    std::vector<bo::InfrastructureEdge> edges = {
        {1, 2, 10.0, "E12"},
        {1, 3, 6.0, "E13"},
        {1, 4, 5.0, "E14"},
        {2, 4, 15.0, "E24"},
        {3, 4, 4.0, "E34"}
    };
    // MST edges should be (3,4)=4, (1,4)=5, (1,2)=10 -> total cost = 19.0
    const bo::MSTResult kruskal = bo::solveInfrastructureMST(nodes, edges, 100.0, "kruskal");
    const bo::MSTResult prim = bo::solveInfrastructureMST(nodes, edges, 100.0, "prim");

    CHECK(kruskal.connected);
    CHECK(prim.connected);
    CHECK(approxEq(kruskal.totalBaselineCost, 19.0));
    CHECK(approxEq(prim.totalBaselineCost, 19.0));
    CHECK(approxEq(kruskal.remainingBudgetForProjects, 81.0));

    std::cout << "[PASS] testMSTKruskalAndPrim\n";
}

void testJsonRoundTrip() {
    const std::string jsonInput = R"({
        "config": {
            "totalBudget": 50,
            "budgetStep": 1,
            "sortCriterion": "roi",
            "sortAlgorithm": "merge_sort",
            "includeTopDownDP": true,
            "enforceConstraints": true,
            "enableInfrastructureMST": false,
            "monteCarloTrials": 200
        },
        "projects": [
            {"id": 1, "name": "A", "sector": "Health", "cost": 10, "expectedBenefit": 60, "divisible": false},
            {"id": 2, "name": "B", "sector": "Edu", "cost": 20, "expectedBenefit": 100, "divisible": false},
            {"id": 3, "name": "C", "sector": "Infra", "cost": 30, "expectedBenefit": 120, "divisible": false}
        ],
        "sectorConstraints": []
    })";

    bo::OptimizationInput parsed;
    std::string err;
    const bool ok = bo::parseOptimizationInputJson(jsonInput, parsed, err);
    CHECK(ok);
    CHECK(parsed.projects.size() == 3);

    bo::OptimizerEngine engine;
    const bo::ComparisonReport report = engine.run(parsed);
    CHECK(approxEq(report.greedy01OptimalityGap, 60.0));

    const std::string outJson = bo::serializeComparisonReportJson(report);
    CHECK(outJson.find("\"greedy01OptimalityGap\":60") != std::string::npos);

    std::cout << "[PASS] testJsonRoundTrip\n";
}

} // namespace

int main() {
    testSortingAlgorithms();
    testZeroOneDPvsGreedyFailure();
    testBoundedAndConstrainedDP();
    testBinarySearchAndMonteCarlo();
    testMSTKruskalAndPrim();
    testJsonRoundTrip();
    std::cout << "\nALL CSE 221 BACKEND UNIT TESTS PASSED!\n";
    return 0;
}
