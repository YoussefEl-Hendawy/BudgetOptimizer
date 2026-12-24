# Financial Resource & Budget Allocation Optimizer (CSE 221)

A full-stack algorithmic decision-support system for **CSE 221: Design and Analysis of Algorithms**. The project cleanly separates a **from-scratch C++17 optimization engine** (`backend/`, standalone CMake project for CLion) from an **interactive dark-mode React dashboard** (`frontend/`).

---

## Key Features & Algorithms (100% From Scratch in C++)

Every core algorithm in `backend/` is hand-written with **zero** `<algorithm>` library calls (`std::sort`, `std::nth_element`, `std::priority_queue` are never used):

- **Dynamic Programming (Primary Engine):**
  - **0/1 Knapsack (Bottom-Up Tabulation + Path Reconstruction)** & **Top-Down Memoization** comparison.
  - **Bounded (Multi-Unit) & Sector-Constrained DP** supporting scalable `maxUnits`, sector min/max budget caps, mutually exclusive groups (`mutexGroup`), and project dependencies (`dependsOnId`).
- **Greedy Algorithms & Optimality Gap Analysis:**
  - **Fractional Budget Allocation** (optimal continuous relaxation sorted by Benefit/Cost ratio).
  - **Greedy 0/1 Heuristic** run side-by-side against 0/1 DP to expose and explain *when and why* Greedy fails on indivisible projects.
- **Divide-and-Conquer & Randomized Algorithms:**
  - **Custom Merge Sort ($O(n \log n)$)** and **Las Vegas Randomized QuickSort** using a hand-written `Xorshift64*` PRNG.
  - **Binary Search Sensitivity Analysis** finding the minimum budget $B^*$ required to achieve a target benefit threshold.
  - **Monte Carlo Stress-Test Simulation** evaluating budget compliance probability and $P_5 / P_{50} / P_{95}$ benefit percentiles under cost/benefit uncertainty.
- **Graph Optimization (Infrastructure Network Mode):**
  - **Kruskal's MST** (custom Merge Sort + Disjoint Set Union with path compression & union by rank) and **Prim's MST** (custom Binary Min-Heap) to connect regional hubs at minimum baseline cost before allocating remaining budget.

---

## Project Structure

```text
BudgetOptimizer/
├── backend/    # Pure C++17 CMake project (standalone for JetBrains CLion)
├── frontend/   # React + TypeScript + Tailwind v4 UI + Electron Desktop Shell
├── release/    # Standalone portable Windows executable (BudgetOptimizer.exe)
├── docs/       # Detailed Backend Technical Manual & Environment Setup Guide
└── README.md
```

---

## Quick Start

### Option A: Launch the Standalone Windows Desktop App (No Browser or Terminal Required)
Double-click **`release\BudgetOptimizer.exe`** directly from Windows Explorer.
- Launches in its own native dark-mode desktop window.
- Bundles `budget_optimizer.exe` and `libwinpthread-1.dll` internally and communicates over Electron IPC (`ipcMain`/`ipcRenderer`) — no Node.js, Vite, or web browser required.

### Option B: Open Root Folder in JetBrains CLion (Switch Terminal vs. Desktop UI)
Open the root **`BudgetOptimizer`** folder in CLion and select any target from the top-right dropdown:
- **`budget_optimizer`** — Build & run the C++ Terminal demo (`--mode demo`).
- **`budget_optimizer_tests`** — Build & run all C++ unit tests.
- **`BudgetOptimizer_UI`** — Recompile C++ edits and launch the Electron Desktop window.
- **`Build_Standalone_EXE`** — Recompile C++ and rebuild **`release\BudgetOptimizer.exe`**.

*(Or open `backend/CMakeLists.txt` standalone for pure C++ only.)*

### Option C: Build & Test via Terminal (CLI)
```powershell
cmake --preset clion-mingw-release
cmake --build --preset clion-mingw-release --target budget_optimizer budget_optimizer_tests
ctest --test-dir cmake-build-release --output-on-failure
cd frontend
npm run electron        # Launch Desktop UI
npm run electron:build  # Rebuild release/BudgetOptimizer.exe
```

### Optional Developer Web Mode
```powershell
cd frontend
npm install
npm start
```
Then open **`http://localhost:5173`** in your browser.

---

## Documentation
- **[Backend Technical Manual](docs/BACKEND_MANUAL.md)** — Complete architecture, data structures, line-by-line algorithm walkthroughs, correctness proofs, and Big-O / Master Theorem complexity analysis.
- **[Setup & Environment Guide](docs/SETUP_AND_ENVIRONMENT_GUIDE.md)** — System audit summary, tool prerequisites, CLion/VS Code build instructions, and troubleshooting.
