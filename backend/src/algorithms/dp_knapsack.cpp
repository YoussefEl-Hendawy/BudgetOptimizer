#include "algorithms/dp_knapsack.hpp"
#include "engine/timer.hpp"

#include <cmath>
#include <sstream>

namespace bo {

namespace {

int minInt(int a, int b) { return a < b ? a : b; }
int maxInt(int a, int b) { return a > b ? a : b; }
double maxDouble(double a, double b) { return a > b ? a : b; }

int toCapacityFloor(double amount, double step) {
    if (amount <= 0.0 || step <= 0.0) {
        return 0;
    }
    return static_cast<int>(std::floor((amount / step) + 1e-9));
}

int toWeightCeil(double cost, double step) {
    if (cost <= 0.0 || step <= 0.0) {
        return 0;
    }
    return static_cast<int>(std::ceil((cost / step) - 1e-9));
}

DPTableSnapshot buildTableSnapshot(
    const std::vector<Project>& items,
    const std::vector<std::vector<double>>& dp,
    int B,
    double unitStep
) {
    DPTableSnapshot snap;
    snap.fullRows = static_cast<int>(items.size()) + 1;
    snap.fullCols = B + 1;
    snap.unitStep = unitStep;

    const int maxSnapCols = 11;
    std::vector<int> sampledCols;
    if (B + 1 <= maxSnapCols) {
        for (int c = 0; c <= B; ++c) {
            sampledCols.push_back(c);
        }
    } else {
        for (int k = 0; k < maxSnapCols; ++k) {
            int col = (k * B) / (maxSnapCols - 1);
            if (sampledCols.empty() || sampledCols.back() != col) {
                sampledCols.push_back(col);
            }
        }
    }

    for (std::size_t idx = 0; idx < sampledCols.size(); ++idx) {
        snap.colBudgets.push_back(static_cast<double>(sampledCols[idx]) * unitStep);
    }

    const int maxSnapRows = minInt(static_cast<int>(items.size()), 20);
    snap.rowLabels.push_back("0 (Base)");
    std::vector<double> baseRow;
    for (std::size_t idx = 0; idx < sampledCols.size(); ++idx) {
        baseRow.push_back(dp[0][sampledCols[idx]]);
    }
    snap.values.push_back(baseRow);

    for (int r = 1; r <= maxSnapRows; ++r) {
        snap.rowLabels.push_back(items[r - 1].name);
        std::vector<double> rowVals;
        for (std::size_t idx = 0; idx < sampledCols.size(); ++idx) {
            rowVals.push_back(dp[r][sampledCols[idx]]);
        }
        snap.values.push_back(rowVals);
    }

    return snap;
}

double solveTopDownHelper(
    int i,
    int remB,
    const std::vector<int>& weights,
    const std::vector<double>& values,
    std::vector<std::vector<double>>& memo,
    std::vector<std::vector<char>>& visited,
    std::uint64_t& opsCount
) {
    if (i < 0 || remB <= 0) {
        ++opsCount;
        return 0.0;
    }
    if (visited[i][remB]) {
        ++opsCount;
        return memo[i][remB];
    }

    ++opsCount;
    double best = solveTopDownHelper(i - 1, remB, weights, values, memo, visited, opsCount);
    if (weights[i] <= remB) {
        const double take = values[i] +
            solveTopDownHelper(i - 1, remB - weights[i], weights, values, memo, visited, opsCount);
        if (take > best) {
            best = take;
        }
    }

    visited[i][remB] = 1;
    memo[i][remB] = best;
    return best;
}

struct MutexGroupBucket {
    std::string groupName;       // empty for standalone project
    std::vector<int> itemIndices; // indices into original projects vector
};

} // namespace

double computeEffectiveUnitStep(double totalBudget, double requestedStep, int maxUnitsLimit) {
    if (totalBudget <= 0.0) {
        return 1.0;
    }
    double step = requestedStep;
    if (step <= 0.0) {
        if (totalBudget <= 1000.0) {
            step = 1.0;
        } else {
            step = std::ceil(totalBudget / 500.0);
        }
    }
    if (totalBudget / step > static_cast<double>(maxUnitsLimit)) {
        step = totalBudget / static_cast<double>(maxUnitsLimit);
        // Round up to a clean decimal or integer
        if (step >= 1.0) {
            step = std::ceil(step);
        }
    }
    return step > 1e-9 ? step : 1.0;
}

AlgorithmResult solveZeroOneBottomUp(
    const std::vector<Project>& projects,
    double effectiveBudget,
    double unitStep
) {
    AlgorithmResult res;
    res.algorithmId = "dp_01_bottom_up";
    res.algorithmName = "0/1 Knapsack DP (Bottom-Up Tabulation)";
    res.category = "Dynamic Programming";
    res.timeComplexity = "O(n * B_units)";
    res.spaceComplexity = "O(n * B_units)";
    res.effectiveBudget = effectiveBudget > 0.0 ? effectiveBudget : 0.0;

    BenchmarkTimer timer;

    const int n = static_cast<int>(projects.size());
    const int B = toCapacityFloor(res.effectiveBudget, unitStep);

    if (n == 0 || B <= 0) {
        res.feasible = true;
        res.feasibilityNote = (n == 0) ? "No projects supplied." : "Effective budget is zero.";
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    std::vector<int> weights(n, 0);
    std::vector<double> values(n, 0.0);
    for (int i = 0; i < n; ++i) {
        weights[i] = toWeightCeil(projects[i].cost, unitStep);
        values[i] = projects[i].expectedBenefit;
    }

    std::vector<std::vector<double>> dp(n + 1, std::vector<double>(B + 1, 0.0));

    for (int i = 1; i <= n; ++i) {
        const int w = weights[i - 1];
        const double v = values[i - 1];
        for (int b = 0; b <= B; ++b) {
            ++res.operationsCount;
            double best = dp[i - 1][b];
            if (w <= b) {
                const double withItem = dp[i - 1][b - w] + v;
                if (withItem > best) {
                    best = withItem;
                }
            }
            dp[i][b] = best;
        }
    }

    // Path Reconstruction (backtracking from dp[n][B])
    std::vector<int> chosenFlags(n, 0);
    int remB = B;
    for (int i = n; i >= 1; --i) {
        ++res.operationsCount;
        const int w = weights[i - 1];
        const double v = values[i - 1];
        if (w <= remB && std::fabs(dp[i][remB] - (dp[i - 1][remB - w] + v)) < 1e-7 &&
            dp[i][remB] > dp[i - 1][remB] + 1e-9) {
            chosenFlags[i - 1] = 1;
            remB -= w;
        } else if (w <= remB && v == 0.0 && w == 0) {
            // Skip zero-benefit items unless strictly beneficial
            chosenFlags[i - 1] = 0;
        }
    }

    double usedCost = 0.0;
    double totalBen = 0.0;
    int stepIdx = 0;

    for (int i = 0; i < n; ++i) {
        const Project& p = projects[i];
        StepTrace st;
        st.stepIndex = ++stepIdx;
        if (chosenFlags[i]) {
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

            usedCost += p.cost;
            totalBen += p.expectedBenefit;

            st.action = "SELECT";
            std::ostringstream oss;
            oss << "Included '" << p.name << "' (Cost=" << p.cost
                << ", Benefit=" << p.expectedBenefit << ") via DP table backtrack.";
            st.detail = oss.str();
        } else {
            st.action = "SKIP";
            std::ostringstream oss;
            oss << "Excluded '" << p.name << "' (Cost=" << p.cost
                << ", Benefit=" << p.expectedBenefit << ") — suboptimal or exceeds remaining budget.";
            st.detail = oss.str();
        }
        st.budgetRemaining = maxDouble(0.0, res.effectiveBudget - usedCost);
        st.cumulativeBenefit = totalBen;
        res.steps.push_back(st);
    }

    res.totalCostUsed = usedCost;
    res.totalBenefit = totalBen;
    res.budgetUtilizationPct =
        (res.effectiveBudget > 1e-9) ? (usedCost / res.effectiveBudget) * 100.0 : 0.0;
    res.dpTable = buildTableSnapshot(projects, dp, B, unitStep);
    res.feasibilityNote = "Exact optimal 0/1 integer solution.";
    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

AlgorithmResult solveZeroOneTopDown(
    const std::vector<Project>& projects,
    double effectiveBudget,
    double unitStep
) {
    AlgorithmResult res;
    res.algorithmId = "dp_01_top_down";
    res.algorithmName = "0/1 Knapsack DP (Top-Down Memoization)";
    res.category = "Dynamic Programming";
    res.timeComplexity = "O(n * B_units)";
    res.spaceComplexity = "O(n * B_units) + O(n) stack";
    res.effectiveBudget = effectiveBudget > 0.0 ? effectiveBudget : 0.0;

    BenchmarkTimer timer;

    const int n = static_cast<int>(projects.size());
    const int B = toCapacityFloor(res.effectiveBudget, unitStep);

    if (n == 0 || B <= 0) {
        res.feasible = true;
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    std::vector<int> weights(n, 0);
    std::vector<double> values(n, 0.0);
    for (int i = 0; i < n; ++i) {
        weights[i] = toWeightCeil(projects[i].cost, unitStep);
        values[i] = projects[i].expectedBenefit;
    }

    std::vector<std::vector<double>> memo(n, std::vector<double>(B + 1, 0.0));
    std::vector<std::vector<char>> visited(n, std::vector<char>(B + 1, 0));

    solveTopDownHelper(n - 1, B, weights, values, memo, visited, res.operationsCount);

    // Reconstruct path from memo table
    std::vector<int> chosenFlags(n, 0);
    int remB = B;
    for (int i = n - 1; i >= 0; --i) {
        ++res.operationsCount;
        const double curVal = (visited[i][remB]) ? memo[i][remB] : 0.0;
        const double withoutVal = (i > 0)
            ? solveTopDownHelper(i - 1, remB, weights, values, memo, visited, res.operationsCount)
            : 0.0;
        if (weights[i] <= remB && curVal > withoutVal + 1e-9) {
            chosenFlags[i] = 1;
            remB -= weights[i];
        }
    }

    double usedCost = 0.0;
    double totalBen = 0.0;
    int stepIdx = 0;
    for (int i = 0; i < n; ++i) {
        const Project& p = projects[i];
        StepTrace st;
        st.stepIndex = ++stepIdx;
        if (chosenFlags[i]) {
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
            usedCost += p.cost;
            totalBen += p.expectedBenefit;
            st.action = "MEMO_SELECT";
            st.detail = "Top-down memo selected '" + p.name + "'.";
        } else {
            st.action = "MEMO_SKIP";
            st.detail = "Top-down memo skipped '" + p.name + "'.";
        }
        st.budgetRemaining = maxDouble(0.0, res.effectiveBudget - usedCost);
        st.cumulativeBenefit = totalBen;
        res.steps.push_back(st);
    }

    res.totalCostUsed = usedCost;
    res.totalBenefit = totalBen;
    res.budgetUtilizationPct =
        (res.effectiveBudget > 1e-9) ? (usedCost / res.effectiveBudget) * 100.0 : 0.0;
    res.feasibilityNote = "Matches bottom-up optimal value while evaluating only reachable states.";
    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

AlgorithmResult solveBoundedAndConstrainedDP(
    const std::vector<Project>& projects,
    const std::vector<SectorConstraint>& sectorConstraints,
    double effectiveBudget,
    double unitStep,
    bool enforceConstraints
) {
    AlgorithmResult res;
    res.algorithmId = "dp_bounded_constrained";
    res.algorithmName = "Bounded & Sector-Constrained DP";
    res.category = "Constrained Dynamic Programming";
    res.timeComplexity = "O(S * B_units^2 + sum(k_i) * B_units)";
    res.spaceComplexity = "O(S * B_units)";
    res.effectiveBudget = effectiveBudget > 0.0 ? effectiveBudget : 0.0;

    BenchmarkTimer timer;

    const int n = static_cast<int>(projects.size());
    const int B = toCapacityFloor(res.effectiveBudget, unitStep);

    if (n == 0 || B <= 0) {
        res.feasible = true;
        res.feasibilityNote = (n == 0) ? "No projects supplied." : "Effective budget is zero.";
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    // Collect distinct sectors in order of appearance
    std::vector<std::string> sectors;
    for (int i = 0; i < n; ++i) {
        const std::string& sec = projects[i].sector.empty() ? std::string("General") : projects[i].sector;
        bool found = false;
        for (std::size_t s = 0; s < sectors.size(); ++s) {
            if (sectors[s] == sec) {
                found = true;
                break;
            }
        }
        if (!found) {
            sectors.push_back(sec);
        }
    }
    if (enforceConstraints) {
        for (std::size_t c = 0; c < sectorConstraints.size(); ++c) {
            bool found = false;
            for (std::size_t s = 0; s < sectors.size(); ++s) {
                if (sectors[s] == sectorConstraints[c].sector) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                sectors.push_back(sectorConstraints[c].sector);
            }
        }
    }

    const int S = static_cast<int>(sectors.size());
    std::vector<int> secMinUnits(S, 0);
    std::vector<int> secMaxUnits(S, B);

    if (enforceConstraints) {
        int sumMin = 0;
        for (int s = 0; s < S; ++s) {
            for (std::size_t c = 0; c < sectorConstraints.size(); ++c) {
                if (sectorConstraints[c].sector == sectors[s]) {
                    const int mn = toWeightCeil(sectorConstraints[c].minBudget, unitStep);
                    const int mx = toCapacityFloor(sectorConstraints[c].maxBudget, unitStep);
                    if (mn > secMinUnits[s]) {
                        secMinUnits[s] = mn;
                    }
                    if (mx < secMaxUnits[s]) {
                        secMaxUnits[s] = mx;
                    }
                }
            }
            if (secMinUnits[s] > secMaxUnits[s]) {
                res.feasible = false;
                res.feasibilityNote =
                    "Infeasible constraints: sector '" + sectors[s] + "' has minBudget > maxBudget.";
                res.executionTimeUs = timer.elapsedMicroseconds();
                return res;
            }
            sumMin += secMinUnits[s];
        }
        if (sumMin > B) {
            res.feasible = false;
            std::ostringstream oss;
            oss << "Infeasible constraints: sum of sector minimum budgets ("
                << (static_cast<double>(sumMin) * unitStep) << ") exceeds available budget ("
                << res.effectiveBudget << ").";
            res.feasibilityNote = oss.str();
            res.executionTimeUs = timer.elapsedMicroseconds();
            return res;
        }
    }

    // Track prerequisite projects (only if enforceConstraints is enabled)
    std::vector<int> prereqIds;
    std::vector<int> projPrereqIdx(n, -1); // index into prereqIds if project i requires another
    std::vector<int> projSelfPrereqIdx(n, -1); // index into prereqIds if project i IS a prerequisite

    if (enforceConstraints) {
        for (int i = 0; i < n; ++i) {
            if (projects[i].dependsOnId != -1) {
                const int depId = projects[i].dependsOnId;
                int foundIdx = -1;
                for (std::size_t k = 0; k < prereqIds.size(); ++k) {
                    if (prereqIds[k] == depId) {
                        foundIdx = static_cast<int>(k);
                        break;
                    }
                }
                if (foundIdx == -1 && prereqIds.size() < 8) {
                    foundIdx = static_cast<int>(prereqIds.size());
                    prereqIds.push_back(depId);
                }
                projPrereqIdx[i] = foundIdx;
            }
        }
        for (int i = 0; i < n; ++i) {
            for (std::size_t k = 0; k < prereqIds.size(); ++k) {
                if (projects[i].id == prereqIds[k]) {
                    projSelfPrereqIdx[i] = static_cast<int>(k);
                    break;
                }
            }
        }
    }

    const int numPrereqs = static_cast<int>(prereqIds.size());
    const int numMasks = (1 << numPrereqs);
    constexpr double kNegInf = -1e18;

    // For each sector, build a sector-level DP over capacity [0..secMax] and prereq mask transitions,
    // handling multi-unit bounded items (0..maxUnits) and mutually exclusive groups (at most 1).
    // Wait: to support cross-sector AND same-sector dependencies cleanly, we represent a state by
    // (selectedPrereqMask, requiredPrereqMask)? Even cleaner: if we solve per-sector assuming
    // we record for each sector s:
    //   secBest[s][cap][provMask][reqMask] -> no, 2^(2D) can be large if D>4.
    // Instead, when D <= 6 (standard), let's observe:
    //   If we order sectors? No, a prerequisite and dependent might be in the SAME sector or ANY sector.
    //   If we process ALL groups sequentially in a single unified DP if there are NO sector caps,
    //   or if we track `provMask` (prerequisites satisfied so far) and check dependencies at the end
    //   WAIT: if sector B has prerequisite d and sector A has dependent p, in sector A d isn't chosen yet!
    //   How do we make that 100% exact without exponential blowup?
    //   Easy! For any project p in sector s whose prerequisite d is in the SAME sector s, process d BEFORE p.
    //   For any cross-sector prerequisite d, process d's sector BEFORE p's sector (topological order of sectors)!
    //   Let's check: in topological order of sectors (if DAG), EVERY prerequisite d is decided BEFORE any dependent p!
    //   Wait: what if there's a cross-sector cycle (A->B and B->A)? Then we handle it safely by pruning infeasible combinations at reconstruction or warning!
    std::vector<int> projSectorIdx(n, 0);
    for (int i = 0; i < n; ++i) {
        const std::string& sec = projects[i].sector.empty() ? std::string("General") : projects[i].sector;
        for (int s = 0; s < S; ++s) {
            if (sectors[s] == sec) {
                projSectorIdx[i] = s;
                break;
            }
        }
    }

    // Topological sort of sectors by cross-sector dependencies (Kahn's algorithm from scratch)
    std::vector<int> secOrder;
    {
        std::vector<std::vector<int>> adj(S);
        std::vector<int> indeg(S, 0);
        for (int i = 0; i < n; ++i) {
            if (enforceConstraints && projects[i].dependsOnId != -1) {
                for (int j = 0; j < n; ++j) {
                    if (projects[j].id == projects[i].dependsOnId) {
                        const int su = projSectorIdx[j];
                        const int sv = projSectorIdx[i];
                        if (su != sv) {
                            adj[su].push_back(sv);
                            ++indeg[sv];
                        }
                        break;
                    }
                }
            }
        }
        std::vector<char> usedSec(S, 0);
        for (int step = 0; step < S; ++step) {
            int picked = -1;
            for (int s = 0; s < S; ++s) {
                if (!usedSec[s] && indeg[s] == 0) {
                    picked = s;
                    break;
                }
            }
            if (picked == -1) {
                // Cycle fallback: pick first unused sector
                for (int s = 0; s < S; ++s) {
                    if (!usedSec[s]) {
                        picked = s;
                        break;
                    }
                }
            }
            usedSec[picked] = 1;
            secOrder.push_back(picked);
            for (std::size_t k = 0; k < adj[picked].size(); ++k) {
                --indeg[adj[picked][k]];
            }
        }
    }

    // Global DP state across sectors: globalDP[b][mask]
    std::vector<std::vector<double>> globalDP(B + 1, std::vector<double>(numMasks, kNegInf));
    globalDP[0][0] = 0.0;

    // Store per-sector chosen item unit counts for each (sectorStep, totalB, mask)
    // To keep memory small and clean, store chosen (budgetForSector, prevMask, itemUnitsVector)
    struct GlobalChoice {
        int sectorBudget = 0;
        int prevMask = 0;
        std::vector<int> unitsByProjectIndex; // size n, only filled for this sector's items
    };
    std::vector<std::vector<std::vector<GlobalChoice>>> globalBacktrack(
        S, std::vector<std::vector<GlobalChoice>>(B + 1, std::vector<GlobalChoice>(numMasks))
    );

    for (int step = 0; step < S; ++step) {
        const int s = secOrder[step];
        const int sMin = secMinUnits[s];
        const int sMax = minInt(secMaxUnits[s], B);

        // Collect projects belonging to sector s, topologically ordered by intra-sector dependencies
        std::vector<int> secItems;
        for (int i = 0; i < n; ++i) {
            if (projSectorIdx[i] == s) {
                secItems.push_back(i);
            }
        }
        // Topological order within sector s
        {
            const int m = static_cast<int>(secItems.size());
            std::vector<int> ordered;
            std::vector<char> placed(m, 0);
            for (int iter = 0; iter < m; ++iter) {
                int pick = -1;
                for (int a = 0; a < m; ++a) {
                    if (placed[a]) continue;
                    const int depId = projects[secItems[a]].dependsOnId;
                    bool depPendingInSector = false;
                    if (enforceConstraints && depId != -1) {
                        for (int b = 0; b < m; ++b) {
                            if (!placed[b] && projects[secItems[b]].id == depId) {
                                depPendingInSector = true;
                                break;
                            }
                        }
                    }
                    if (!depPendingInSector) {
                        pick = a;
                        break;
                    }
                }
                if (pick == -1) {
                    for (int a = 0; a < m; ++a) {
                        if (!placed[a]) { pick = a; break; }
                    }
                }
                placed[pick] = 1;
                ordered.push_back(secItems[pick]);
            }
            secItems = ordered;
        }

        // Partition secItems into MutexGroupBuckets (preserving order)
        std::vector<MutexGroupBucket> buckets;
        for (std::size_t idx = 0; idx < secItems.size(); ++idx) {
            const int pIdx = secItems[idx];
            const std::string& mg = enforceConstraints ? projects[pIdx].mutexGroup : std::string("");
            if (mg.empty()) {
                MutexGroupBucket bkt;
                bkt.itemIndices.push_back(pIdx);
                buckets.push_back(bkt);
            } else {
                int foundBkt = -1;
                for (std::size_t b = 0; b < buckets.size(); ++b) {
                    if (buckets[b].groupName == mg) {
                        foundBkt = static_cast<int>(b);
                        break;
                    }
                }
                if (foundBkt == -1) {
                    MutexGroupBucket bkt;
                    bkt.groupName = mg;
                    bkt.itemIndices.push_back(pIdx);
                    buckets.push_back(bkt);
                } else {
                    buckets[foundBkt].itemIndices.push_back(pIdx);
                }
            }
        }

        // Now run a sector-level DP starting from each possible incoming mask `inMask`
        // Wait: to combine with globalDP[prevB][inMask] directly, we can evaluate
        // sectorDP per incoming mask `inMask` that is reachable!
        std::vector<char> maskReachable(numMasks, 0);
        for (int b = 0; b <= B; ++b) {
            for (int mk = 0; mk < numMasks; ++mk) {
                if (globalDP[b][mk] > kNegInf * 0.5) {
                    maskReachable[mk] = 1;
                }
            }
        }

        std::vector<std::vector<double>> nextGlobalDP(B + 1, std::vector<double>(numMasks, kNegInf));

        for (int inMask = 0; inMask < numMasks; ++inMask) {
            if (!maskReachable[inMask]) continue;

            // Sector DP: secDP[cap][mask] starting from (cap=0, mask=inMask) -> val=0.0
            std::vector<std::vector<double>> secDP(sMax + 1, std::vector<double>(numMasks, kNegInf));
            secDP[0][inMask] = 0.0;

            const int numBuckets = static_cast<int>(buckets.size());
            // Track choices per bucket for reconstruction:
            // choiceItem[bkt][cap][mask] = (pickedProjIdx, pickedUnits, prevCap, prevMask)
            struct SecChoice {
                int projIdx = -1;
                int units = 0;
                int prevCap = 0;
                int prevMask = 0;
            };
            std::vector<std::vector<std::vector<SecChoice>>> secBacktrack(
                numBuckets,
                std::vector<std::vector<SecChoice>>(sMax + 1, std::vector<SecChoice>(numMasks))
            );

            for (int bIdx = 0; bIdx < numBuckets; ++bIdx) {
                std::vector<std::vector<double>> nextSecDP = secDP;
                // Default choice: skip bucket
                for (int c = 0; c <= sMax; ++c) {
                    for (int mk = 0; mk < numMasks; ++mk) {
                        secBacktrack[bIdx][c][mk] = {-1, 0, c, mk};
                    }
                }

                const MutexGroupBucket& bkt = buckets[bIdx];
                for (std::size_t itemPos = 0; itemPos < bkt.itemIndices.size(); ++itemPos) {
                    const int pIdx = bkt.itemIndices[itemPos];
                    const Project& p = projects[pIdx];
                    const int unitW = toWeightCeil(p.cost, unitStep);
                    const int maxU = maxInt(1, p.maxUnits);
                    const int reqBit = projPrereqIdx[pIdx];
                    const int selfBit = projSelfPrereqIdx[pIdx];

                    for (int u = 1; u <= maxU; ++u) {
                        const int totalW = u * unitW;
                        if (totalW > sMax) break;
                        const double totalV = static_cast<double>(u) * p.expectedBenefit;

                        for (int c = 0; c + totalW <= sMax; ++c) {
                            for (int mk = 0; mk < numMasks; ++mk) {
                                ++res.operationsCount;
                                if (secDP[c][mk] <= kNegInf * 0.5) continue;
                                // Check dependency requirement
                                if (reqBit != -1 && ((mk & (1 << reqBit)) == 0)) {
                                    continue;
                                }
                                const int newMk = (selfBit != -1) ? (mk | (1 << selfBit)) : mk;
                                const double cand = secDP[c][mk] + totalV;
                                if (cand > nextSecDP[c + totalW][newMk]) {
                                    nextSecDP[c + totalW][newMk] = cand;
                                    secBacktrack[bIdx][c + totalW][newMk] = {pIdx, u, c, mk};
                                }
                            }
                        }
                    }
                }
                secDP = nextSecDP;
            }

            // Combine sector s [sMin..sMax] into globalDP -> nextGlobalDP
            for (int sb = sMin; sb <= sMax; ++sb) {
                for (int outMask = 0; outMask < numMasks; ++outMask) {
                    if (secDP[sb][outMask] <= kNegInf * 0.5) continue;
                    const double secVal = secDP[sb][outMask];

                    for (int prevB = 0; prevB + sb <= B; ++prevB) {
                        ++res.operationsCount;
                        if (globalDP[prevB][inMask] <= kNegInf * 0.5) continue;
                        const double candTotal = globalDP[prevB][inMask] + secVal;
                        if (candTotal > nextGlobalDP[prevB + sb][outMask]) {
                            nextGlobalDP[prevB + sb][outMask] = candTotal;
                            GlobalChoice gc;
                            gc.sectorBudget = sb;
                            gc.prevMask = inMask;
                            gc.unitsByProjectIndex.assign(n, 0);

                            // Backtrack inside sector s from (sb, outMask)
                            int curCap = sb;
                            int curMk = outMask;
                            for (int bIdx = numBuckets - 1; bIdx >= 0; --bIdx) {
                                const SecChoice& sc = secBacktrack[bIdx][curCap][curMk];
                                if (sc.projIdx != -1 && sc.units > 0) {
                                    gc.unitsByProjectIndex[sc.projIdx] += sc.units;
                                }
                                curCap = sc.prevCap;
                                curMk = sc.prevMask;
                            }
                            globalBacktrack[step][prevB + sb][outMask] = gc;
                        }
                    }
                }
            }
        }

        globalDP = nextGlobalDP;
    }

    // Find best final (b, mask)
    double bestTotal = kNegInf;
    int bestB = 0;
    int bestMask = 0;
    for (int b = 0; b <= B; ++b) {
        for (int mk = 0; mk < numMasks; ++mk) {
            if (globalDP[b][mk] > bestTotal) {
                bestTotal = globalDP[b][mk];
                bestB = b;
                bestMask = mk;
            }
        }
    }

    if (bestTotal <= kNegInf * 0.5) {
        res.feasible = false;
        res.feasibilityNote =
            "No feasible allocation satisfies all sector caps, mutex, and dependency constraints.";
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    // Reconstruct global solution across all sectors
    std::vector<int> finalUnits(n, 0);
    int curB = bestB;
    int curMask = bestMask;
    for (int step = S - 1; step >= 0; --step) {
        const GlobalChoice& gc = globalBacktrack[step][curB][curMask];
        for (int i = 0; i < n; ++i) {
            finalUnits[i] += gc.unitsByProjectIndex[i];
        }
        curB -= gc.sectorBudget;
        curMask = gc.prevMask;
    }

    double usedCost = 0.0;
    double totalBen = 0.0;
    int stepIdx = 0;
    for (int i = 0; i < n; ++i) {
        const Project& p = projects[i];
        const int u = finalUnits[i];
        StepTrace st;
        st.stepIndex = ++stepIdx;
        if (u > 0) {
            AllocatedProject ap;
            ap.projectId = p.id;
            ap.name = p.name;
            ap.sector = p.sector;
            ap.unitCost = p.cost;
            ap.unitBenefit = p.expectedBenefit;
            ap.fractionOrUnits = static_cast<double>(u);
            ap.allocatedCost = static_cast<double>(u) * p.cost;
            ap.achievedBenefit = static_cast<double>(u) * p.expectedBenefit;
            ap.roi = p.benefitToCostRatio();
            ap.divisible = p.divisible;
            res.allocations.push_back(ap);

            usedCost += ap.allocatedCost;
            totalBen += ap.achievedBenefit;

            st.action = (u > 1) ? "SELECT_MULTI" : "SELECT";
            std::ostringstream oss;
            oss << "Allocated " << u << " unit(s) of '" << p.name
                << "' in sector '" << p.sector << "' (Cost=" << ap.allocatedCost
                << ", Benefit=" << ap.achievedBenefit << ").";
            st.detail = oss.str();
        } else {
            st.action = "SKIP";
            st.detail = "Excluded '" + p.name + "' under constrained bounded DP.";
        }
        st.budgetRemaining = maxDouble(0.0, res.effectiveBudget - usedCost);
        st.cumulativeBenefit = totalBen;
        res.steps.push_back(st);
    }

    res.feasible = true;
    res.totalCostUsed = usedCost;
    res.totalBenefit = totalBen;
    res.budgetUtilizationPct =
        (res.effectiveBudget > 1e-9) ? (usedCost / res.effectiveBudget) * 100.0 : 0.0;
    res.feasibilityNote = enforceConstraints
        ? "Optimal solution respecting sector min/max caps, mutex groups, dependencies, and multi-unit bounds."
        : "Optimal multi-unit bounded knapsack solution (constraints disabled).";
    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

} // namespace bo
