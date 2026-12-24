# Backend Technical Manual (`backend/`) — CSE 221: Design and Analysis of Algorithms

This manual explains every module, data structure, algorithm, complexity proof, and extension point in the pure C++17 `backend/` codebase so your team can confidently present and defend every line of code during graded evaluation.

---

## 1. Strict CSE 221 Compliance & Design Guarantees

1. **Zero Pre-Built Algorithm Libraries:**
   - The entire `backend/` directory contains **zero** `#include <algorithm>` directives and **zero** calls to `std::sort`, `std::nth_element`, `std::lower_bound`, `std::make_heap`, or `std::priority_queue`.
   - All sorting, searching, dynamic programming, greedy selection, randomized number generation, binary min-heap operations, and disjoint-set union (Union-Find) structures are implemented **from scratch**.
   - Only standard containers (`std::vector`, `std::string`), timing (`std::chrono`), math (`<cmath>`), and standard I/O/streams are used.
2. **Zero External Dependencies:**
   - Even JSON parsing and serialization (`src/engine/json_codec.cpp`) are implemented from scratch via a lightweight recursive-descent parser so `backend/` compiles standalone in CLion or any C++17 compiler without third-party packages.
3. **Standalone Separation of Concerns:**
   - `backend/` has zero UI or networking code. It compiles to:
     - `budget_optimizer_core` (static library)
     - `budget_optimizer` (standalone CLI + `json-stdin` / `json-file` / `demo` executable)
     - `budget_optimizer_tests` (CTest verification suite)

---

## 2. System Architecture & File Map

```text
backend/
├── CMakeLists.txt                  # Standalone CMake build + CTest + MinGW DLL handling
├── CMakePresets.json               # Preconfigured CLion MinGW Debug/Release Ninja presets
├── main.cpp                        # CLI entrypoint (--mode demo | json-stdin | json-file)
├── include/
│   ├── models/
│   │   ├── project.hpp             # Project, SectorConstraint, InfraNode/Edge, OptimizationConfig
│   │   └── allocation_result.hpp   # AlgorithmResult, DPTableSnapshot, StepTrace, ComparisonReport
│   ├── algorithms/
│   │   ├── prng.hpp                # Custom Xorshift64* PRNG + Box-Muller normal generator
│   │   ├── sorting.hpp             # Custom Merge Sort & Las Vegas Randomized QuickSort
│   │   ├── dp_knapsack.hpp         # 0/1 Bottom-Up, 0/1 Top-Down, Bounded & Sector-Constrained DP
│   │   ├── greedy_allocator.hpp    # Fractional Greedy, Greedy 0/1 Heuristic, Gap Analyzer
│   │   ├── binary_search.hpp       # Monotonic Binary Search for Budget Sensitivity
│   │   ├── monte_carlo.hpp         # Randomized Cost/Benefit Stress-Test Simulation
│   │   └── mst.hpp                 # DisjointSetUnion, CustomMinHeap, Kruskal's & Prim's MST
│   └── engine/
│       ├── timer.hpp               # BenchmarkTimer (std::chrono::steady_clock microseconds)
│       ├── json_codec.hpp          # Zero-dependency JSON parser & serializer
│       └── optimizer_engine.hpp    # Orchestrator + O(n*B) vs O(n log n) Scaling Benchmark
├── src/
│   ├── algorithms/*.cpp            # Modular implementations of all headers above
│   └── engine/*.cpp                # Engine orchestration & JSON codec implementation
└── tests/
    └── test_algorithms.cpp         # Unit tests verifying every algorithm & constraint
```

### Data Flow
1. `main.cpp` constructs an `bo::OptimizationInput` (either built-in demo data or parsed via `bo::parseOptimizationInputJson`).
2. `bo::OptimizerEngine::run(input)` executes:
   1. Optional **Infrastructure MST** (`solveInfrastructureMST`), deducting the minimum connectivity cost from `totalBudget` to yield `effectiveBudget`.
   2. **DP Quantization Step** (`computeEffectiveUnitStep`) to map continuous dollar budgets into discrete integer units `B_units`.
   3. **Sorting Benchmark** (`benchmarkSorters`), timing both custom Merge Sort and Randomized QuickSort.
   4. **Core Allocators**: `solveZeroOneBottomUp`, `solveZeroOneTopDown`, `solveBoundedAndConstrainedDP`, `solveFractionalGreedy`, and `solveGreedy01Heuristic`.
   5. **Greedy Failure Analysis** (`explainGreedyVsDPGap`), quantifying the optimality gap between 0/1 DP and Greedy 0/1.
   6. **Binary Search Sensitivity** (`analyzeBudgetSensitivity`), locating minimum budget $B^*$ for target benefit $T$ and sampling the sensitivity curve.
   7. **Monte Carlo Simulation** (`runMonteCarloSimulation`) on both the 0/1 DP and Greedy 0/1 portfolios.
   8. **Empirical Complexity Scaling** (`runScalingBenchmark`) across $n \in \{5, 10, 20, 40, 80\}$.
3. `bo::serializeComparisonReportJson` formats the resulting `bo::ComparisonReport` into JSON for the frontend or console summary.

---

## 3. Data Structures Used & Rationale

| Data Structure | File | Purpose & Why Chosen |
|---|---|---|
| `std::vector<std::vector<double>> dp` | `dp_knapsack.cpp` | Stores full 2D subproblem values $dp[i][b]$ so backward path reconstruction can trace exact `SELECT`/`SKIP` decisions and populate `DPTableSnapshot` for the UI Inspector. |
| `std::vector<double> dpRow` | `binary_search.cpp` | Space-optimized 1D backward-updated DP table $O(B_{\text{units}})$ used when only optimal values across all budgets $[0..B]$ are needed for Binary Search. |
| `MutexGroupBucket` + Bitmask `mk` | `dp_knapsack.cpp` | Groups mutually exclusive projects into Multiple-Choice buckets and tracks satisfied prerequisite IDs via an integer bitmask ($2^D$ states) across topologically sorted sectors. |
| Reusable Scratch `buffer` | `sorting.cpp` | Allocated once in `mergeSortProjects` / `mergeSortDoubles` / `mergeSortEdges` instead of allocating inside recursive merge calls, avoiding $O(n \log n)$ heap allocations. |
| `DisjointSetUnion` (`parent_`, `rank_`) | `mst.hpp` / `mst.cpp` | Implements Path Compression (`find`) and Union by Rank (`unite`) for nearly $O(\alpha(V))$ amortized cycle detection in Kruskal's MST. |
| `CustomMinHeap` (`std::vector<PrimHeapItem>`) | `mst.cpp` | Binary Min-Heap with explicit `siftUp` and `siftDown` replacing `std::priority_queue` for Prim's MST. |
| `Xorshift64PRNG` | `prng.hpp` / `prng.cpp` | SplitMix64-seeded Xorshift64* generator + Box-Muller transform for deterministic, reproducible Las Vegas QuickSort pivots and Monte Carlo sampling. |

---

## 4. Algorithm-by-Algorithm Deep Dive

### 4.1 0/1 Knapsack DP (Bottom-Up Tabulation + Path Reconstruction)
- **File & Function:** `src/algorithms/dp_knapsack.cpp` -> `bo::solveZeroOneBottomUp`
- **Real-World Role:** Finds the provably maximum total societal/economic benefit achievable from indivisible (all-or-nothing) projects without exceeding the effective budget $B$.
- **Code Walkthrough:**
  1. Converts continuous budget $B$ into discrete integer capacity `B = toCapacityFloor(effectiveBudget, unitStep)` and each project cost into `weights[i] = toWeightCeil(cost, unitStep)` (rounding weights conservatively up so the continuous budget is never violated).
  2. Allocates `dp[n + 1][B + 1]` initialized to `0.0`.
  3. Iterates `i = 1..n`, `b = 0..B`, evaluating the Bellman recurrence:
     $$\text{dp}[i][b] = \max\Big(\text{dp}[i-1][b],\ \text{dp}[i-1][b - w_i] + v_i\Big) \quad (\text{if } w_i \le b)$$
  4. **Path Reconstruction:** Walks backward from `i = n` down to `1` with `remB = B`. If `dp[i][remB]` equals `dp[i-1][remB - w_i] + v_i` and strictly beats `dp[i-1][remB]`, marks project `i-1` as `SELECT` and subtracts `w_i` from `remB`.
  5. Records `buildTableSnapshot` (up to 11 sampled capacity columns) and `StepTrace` logs.
- **Correctness Rationale:** Optimal substructure holds because any optimal subset on items $\{1..i\}$ within budget $b$ either excludes item $i$ (so the remaining subset must be optimal on $\{1..i-1\}$ with budget $b$) or includes item $i$ (so the remaining subset must be optimal on $\{1..i-1\}$ with budget $b - w_i$).
- **Complexity:**
  - **Time:** $\Theta(n \cdot B_{\text{units}})$ to fill the table + $\Theta(n)$ for backtracking = **$O(n \cdot B_{\text{units}})$** (pseudo-polynomial in the numeric value of $B$, reflecting NP-hardness of 0/1 Knapsack).
  - **Space:** **$O(n \cdot B_{\text{units}})$** for full path reconstruction and table snapshot.

### 4.2 0/1 Knapsack DP (Top-Down Memoization)
- **File & Function:** `src/algorithms/dp_knapsack.cpp` -> `bo::solveZeroOneTopDown` & `solveTopDownHelper`
- **Real-World Role:** Demonstrates memoized recursive DP side-by-side against bottom-up tabulation; visits only reachable `(i, remB)` states rather than filling every cell.
- **Code Walkthrough:** Recursively calls `solveTopDownHelper(i - 1, remB)` (skip) and `values[i] + solveTopDownHelper(i - 1, remB - weights[i])` (take), caching results in `memo[i][remB]` guarded by `visited[i][remB]`. Backtracks using cached values to reconstruct the exact same optimal project set.
- **Complexity:**
  - **Time:** **$O(n \cdot B_{\text{units}})$** worst case (each state computed at most once; often fewer operations than bottom-up when item costs are large multiples).
  - **Space:** **$O(n \cdot B_{\text{units}})$** memoization table + **$O(n)$** call stack depth.

### 4.3 Bounded (Multi-Unit) & Sector-Constrained DP
- **File & Function:** `src/algorithms/dp_knapsack.cpp` -> `bo::solveBoundedAndConstrainedDP`
- **Real-World Role:** Handles real-world policy rules: scalable multi-unit investments (`maxUnits > 1`, e.g., funding 1–3 modular microgrids), per-sector minimum/maximum budget caps (`[L_s, U_s]`), mutually exclusive alternatives (`mutexGroup`), and project prerequisites (`dependsOnId`).
- **Code Walkthrough:**
  1. Collects all distinct sectors and validates `[secMinUnits[s], secMaxUnits[s]]`. If `sum(secMinUnits) > B` or `min > max`, immediately returns `feasible = false`.
  2. Orders sectors topologically using Kahn's algorithm based on cross-sector dependencies, and orders items within each sector topologically so every prerequisite precedes its dependent.
  3. Partitions items within each sector into `MutexGroupBucket`s (at most 1 project chosen per non-empty `mutexGroup`).
  4. Runs an intra-sector bounded multiple-choice DP (`secDP[cap][mask]`), testing unit multiplicities `u = 1..maxUnits` and checking `dependsOnId` bitmask bits (`reqBit`).
  5. Merges each sector's budget slice `sb in [sMin..sMax]` into `globalDP[prevB + sb][outMask]`, storing backtracking records (`secBacktrack`, `globalBacktrack`) for full project-level unit reconstruction.
- **Complexity:**
  - **Time:** $O\big(S \cdot (B_{\text{units}}^2 + \sum_i k_i \cdot B_{\text{units}}) \cdot 2^D\big)$ where $S$ is the number of sectors, $k_i = \text{maxUnits}_i$, and $D$ is the number of distinct prerequisite projects (typically $D \le 4$, so $2^D$ is tiny).
  - **Space:** $O(S \cdot B_{\text{units}} \cdot 2^D)$.

### 4.4 Fractional Budget Allocation (Greedy by Benefit-to-Cost Ratio)
- **File & Function:** `src/algorithms/greedy_allocator.cpp` -> `bo::solveFractionalGreedy`
- **Real-World Role:** Computes the provably optimal allocation when initiatives can be partially funded (e.g., funding 60% of a training grant or supply airlift), serving as the continuous relaxation upper bound.
- **Code Walkthrough:** Copies projects, sorts them in descending order of `benefit / cost` using the configured custom sorter (`mergeSortProjects` or `randomizedQuickSortProjects`), takes full projects while `cost <= remaining`, and funds `remaining / p.cost` of the boundary item.
- **Correctness Proof Sketch (Exchange Argument):** Suppose an optimal fractional allocation differs from the greedy ROI-sorted allocation at the first item $i$ where greedy takes more weight of $i$. Because every remaining unit of weight in the non-greedy solution must come from items $j > i$ with $v_j / w_j \le v_i / w_i$, replacing $\delta$ cost from $j$ with $\delta$ cost from $i$ increases total benefit by $\delta (v_i/w_i - v_j/w_j) \ge 0$. Thus, greedy is always optimal for fractional knapsack.
- **Complexity:**
  - **Time:** **$O(n \log n)$** for sorting + $O(n)$ linear scan = **$O(n \log n)$**.
  - **Space:** **$O(n)$** for the sorted copy and scratch buffer.

### 4.5 Greedy 0/1 Heuristic & Why Greedy Fails on Indivisible Projects
- **File & Function:** `src/algorithms/greedy_allocator.cpp` -> `bo::solveGreedy01Heuristic`, `bo::explainGreedyVsDPGap`
- **Real-World Role:** Deliberately run alongside 0/1 DP to illustrate **why Greedy fails without optimal substructure under 0/1 constraints**.
- **Code Walkthrough:** Sorts projects by the selected criterion (`ROI_DESC` by default) and greedily selects each whole project if `p.cost <= remaining`, skipping items that do not fit without backtracking.
- **Why Greedy Fails (Counterexample built into the `Greedy Failure Showcase` preset):**
  - Budget $B = 50$.
  - Project A: Cost $= 10$, Benefit $= 60$ ($\text{ROI} = 6.0$).
  - Project B: Cost $= 20$, Benefit $= 100$ ($\text{ROI} = 5.0$).
  - Project C: Cost $= 30$, Benefit $= 120$ ($\text{ROI} = 4.0$).
  - **Greedy 0/1** picks A (rem $= 40$), then B (rem $= 20$), and cannot fit C $\implies$ Benefit $= 160$ with $20$ budget stranded!
  - **0/1 Knapsack DP** skips A and selects B + C $\implies$ Cost $= 50$, Benefit $= 220$ (**37.5% higher** than Greedy, or a $27.3\%$ loss by Greedy!).
- **Complexity:** **Time:** $O(n \log n)$; **Space:** $O(n)$.

### 4.6 Custom Merge Sort
- **File & Function:** `src/algorithms/sorting.cpp` -> `bo::mergeSortProjects`, `mergeSortRec`, `mergeProjectRanges` (plus `mergeSortDoubles`, `mergeSortEdges`)
- **Real-World Role:** Deterministically ranks projects by ROI, Benefit, Cost, or Priority; sorts Monte Carlo outcomes for percentile extraction; sorts graph edges for Kruskal's MST.
- **Code Walkthrough:** Recursively splits `[left..right]` at `mid = left + (right - left) / 2`, sorts both halves, and merges via a single preallocated `buffer`, counting exact comparisons and array writes.
- **Complexity (Master Theorem):**
  $$T(n) = 2T(n/2) + \Theta(n)$$
  With $a = 2, b = 2, f(n) = \Theta(n)$ and $n^{\log_b a} = n^{\log_2 2} = n^1$, **Master Theorem Case 2** gives **$T(n) = \Theta(n \log n)$** worst-case, average-case, and best-case.
  **Space:** **$O(n)$** auxiliary buffer + $O(\log n)$ recursion stack.

### 4.7 Las Vegas Randomized QuickSort
- **File & Function:** `src/algorithms/sorting.cpp` -> `bo::randomizedQuickSortProjects`, `randomizedPartition`
- **Real-World Role:** Benchmarks randomized divide-and-conquer against deterministic Merge Sort on project rankings.
- **Code Walkthrough:** Picks `pivotIdx = rng.nextInt(low, high)` uniformly using `Xorshift64PRNG`, swaps it to `high`, partitions elements around `pivot` using `projectComesBefore`, and recurses on `[low..p-1]` and `[p+1..high]`.
- **Complexity:** Because the pivot is chosen uniformly at random (Las Vegas: always produces the exact sorted output, only runtime is randomized), the expected number of comparisons satisfies $E[C_n] \le 2 n \ln n \implies$ **$O(n \log n)$ expected time** regardless of input order (worst-case $O(n^2)$ occurs with negligible probability). **Space:** **$O(\log n)$** expected recursion stack (in-place).

### 4.8 Binary Search for Budget Sensitivity Analysis
- **File & Function:** `src/algorithms/binary_search.cpp` -> `bo::analyzeBudgetSensitivity`
- **Real-World Role:** Answers the planning question: *"What is the minimum budget $B^*$ needed to reach a target societal benefit $T$?"* and generates the benefit-vs-budget curve.
- **Code Walkthrough:**
  1. Computes a space-optimized 1D 0/1 DP array `dpRow[0..B]` where `dpRow[b]` is the exact optimal benefit for budget `b`.
  2. **Monotonicity:** Since every project's benefit $\ge 0$, increasing budget from $b_1$ to $b_2 \ge b_1$ can never reduce the feasible subset space, so `dpRow[0] <= dpRow[1] <= ... <= dpRow[B]`.
  3. Runs iterative binary search over `[low = 0 .. high = B]`: probes `mid = low + (high - low) / 2`; if `dpRow[mid] >= targetBenefit`, records `answerIdx = mid` and narrows to `high = mid - 1` (`BS_FEASIBLE`); otherwise raises `low = mid + 1` (`BS_TOO_LOW`).
- **Complexity:**
  - **Table Precomputation:** $O(n \cdot B_{\text{units}})$ time, $O(B_{\text{units}})$ space.
  - **Binary Search Phase:** $T(B) = T(B/2) + O(1) \implies$ **$O(\log B_{\text{units}})$** iterations/probes.

### 4.9 Monte Carlo Simulation (Randomized Risk Stress-Testing)
- **File & Function:** `src/algorithms/monte_carlo.cpp` -> `bo::runMonteCarloSimulation`
- **Real-World Role:** Quantifies the hidden risk of tight DP budget packing vs. Greedy slack under real-world cost overruns and benefit uncertainty.
- **Code Walkthrough:** Runs `trials` iterations. For every allocated project, generates normal perturbations via Box-Muller (`rng.nextStandardNormal()`), adding a positive overrun drift (`costOverrunMean`) to costs and symmetric noise to benefits. Tracks the fraction of trials staying within `budgetLimit`, sorts simulated benefits with `mergeSortDoubles`, and extracts $P_5$, $P_{50}$, $P_{95}$, and a 10-bin histogram.
- **Complexity:** **Time:** $O(T \cdot m + T \log T)$ where $T$ = trials and $m$ = allocated projects; **Space:** $O(T)$.

### 4.10 Minimum Spanning Tree (Kruskal's & Prim's from Scratch)
- **File & Function:** `src/algorithms/mst.cpp` -> `bo::solveInfrastructureMST`, `DisjointSetUnion`, `CustomMinHeap`
- **Real-World Role:** In *Infrastructure Network Mode*, determines the minimum baseline cost to connect all regional hubs (e.g., fiber ring or power grid) before allocating remaining budget to candidate projects.
- **Code Walkthrough:**
  - **Kruskal's:** Sorts edges ascending by cost via `mergeSortEdges`, then iterates edges using `DisjointSetUnion::unite` (path compression + union by rank) until $V - 1$ edges connect the graph (`MST_ADD` vs `MST_CYCLE_SKIP`).
  - **Prim's:** Builds an adjacency list, starts at hub `0`, pushes incident edges into `CustomMinHeap`, and repeatedly pops the minimum-cost edge to an unvisited hub (`siftUp`/`siftDown`).
- **Correctness (Cut Property):** For any cut $(S, V \setminus S)$, the minimum-weight edge crossing the cut is guaranteed to belong to some MST. Both Kruskal (minimum edge not creating a cycle) and Prim (minimum edge crossing the visited cut) always pick a safe cut-crossing edge.
- **Complexity:**
  - **Kruskal's:** **$O(E \log E)$** (dominated by custom Merge Sort; Union-Find takes $O(E \cdot \alpha(V))$). **Space:** $O(V + E)$.
  - **Prim's:** **$O((V + E) \log V)$** using the binary min-heap. **Space:** $O(V + E)$.

---

## 5. How to Modify & Extend in CLion

### Adding a New Optimization Algorithm
1. Declare the solver function in `backend/include/algorithms/` (e.g., `my_solver.hpp`) returning `bo::AlgorithmResult`.
2. Implement it in `backend/src/algorithms/my_solver.cpp` (remember: **no `<algorithm>`**; reuse `mergeSortProjects` or `Xorshift64PRNG` as needed, and record `BenchmarkTimer`, `operationsCount`, and `StepTrace`).
3. Register the `.cpp` file inside `add_library(budget_optimizer_core STATIC ...)` in `backend/CMakeLists.txt`.
4. Call your solver inside `OptimizerEngine::run()` in `backend/src/engine/optimizer_engine.cpp` and push its `AlgorithmResult` into `report.algorithmResults`.
5. Add a unit test in `backend/tests/test_algorithms.cpp` and run CTest. The React frontend automatically renders any new entry in `report.algorithmResults`!

### Adding a New Project Attribute or Constraint
1. Add the field to `bo::Project` (or `bo::OptimizationConfig`) in `backend/include/models/project.hpp`.
2. Parse the new JSON key in `parseOptimizationInputJson()` inside `backend/src/engine/json_codec.cpp`.
3. Enforce it inside `solveBoundedAndConstrainedDP()` in `backend/src/algorithms/dp_knapsack.cpp`.
4. Mirror the field in `frontend/src/types.ts` and `frontend/src/components/ProjectsPanel.tsx`.
