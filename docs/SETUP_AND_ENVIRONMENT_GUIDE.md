# Setup, Environment & Build Guide — BudgetOptimizer (CSE 221)

This guide helps every team member set up the C++17 backend (in **JetBrains CLion**, **VS Code**, or the terminal) and run the full-stack React + C++ dashboard locally.

---

## 1. System Audit Summary (Reference Workstation)

During initial environment inspection on Windows, the following tools were found vs. installed:

| Tool / Component | Initial Status | Action Taken / Final Version |
|---|---|---|
| **Git** | Already installed (`C:\Program Files\Git\cmd\git.exe`) | Ready to use |
| **JetBrains CLion** | Already installed (`CLion 2026.1.1`) with bundled CMake `4.3.1`, Ninja `1.13.2`, MinGW-w64 GCC `15.2.0` | Configured `backend/CMakePresets.json` to target CLion's GCC `15.2.0` cleanly |
| **Legacy MinGW (`C:\MinGW\bin`)** | Found on system `PATH` (GCC `6.3.0` from 2016, missing `mingw32-make` and full C++17) | Left untouched on `PATH`; bypassed cleanly via `CMakePresets.json` / CLion toolchain |
| **CMake (Global CLI)** | Missing from global `PATH` | Installed `Kitware.CMake` **v4.4.4** via `winget` |
| **Ninja (Global CLI)** | Missing from global `PATH` | Installed `Ninja-build.Ninja` **v1.13.2** via `winget` |
| **Node.js & npm** | Missing | Installed `OpenJS.NodeJS.LTS` **v26.15.1** (`npm 11.21.3`) via `winget` |
| **PowerShell Script Policy** | `Undefined` (blocked `npm.ps1`) | Set `CurrentUser` ExecutionPolicy to `RemoteSigned` so `npm` works directly |

---

## 2. Prerequisites for Teammates

To build and run the full project on a fresh Windows (or macOS/Linux) laptop, install:

1. **C++17 Compiler + Build Tools (Choose Option A or B):**
   - **Option A (Recommended — JetBrains CLion):** Install [JetBrains CLion](https://www.jetbrains.com/clion/) (includes bundled MinGW-w64 GCC, CMake, and Ninja out of the box on Windows).
   - **Option B (Standalone CLI / VS Code on Windows):**
     - [CMake 3.16+](https://cmake.org/download/) (`winget install Kitware.CMake`)
     - [Ninja](https://ninja-build.org/) (`winget install Ninja-build.Ninja`)
     - Modern MinGW-w64 GCC (`winget install BrechtSanders.WinLibs.POSIX.UCRT`) or Visual Studio Build Tools (MSVC).
     - *(Linux/macOS)*: `sudo apt install build-essential cmake ninja-build` or `xcode-select --install && brew install cmake ninja`.
2. **Node.js LTS (v20+ / v22+ / v26+):**
   - Download from [nodejs.org](https://nodejs.org/) or run `winget install OpenJS.NodeJS.LTS`.

---

## 3. Opening & Running the Project in JetBrains CLion

### Recommended: Open the Root `BudgetOptimizer` Folder
A lightweight root [CMakeLists.txt](../CMakeLists.txt) wraps `backend/` via `add_subdirectory(backend)`, and shared run configurations in `.run/` (`.run/BudgetOptimizer_UI.run.xml` and `.run/Build_Standalone_EXE.run.xml`) appear automatically in CLion's top-right **Run/Debug Configurations** dropdown:

1. Launch **CLion** → **Open** → select the root **`BudgetOptimizer`** folder (or `BudgetOptimizer/CMakeLists.txt`).
2. In **Settings → Build, Execution, Deployment → Toolchains**, verify **MinGW** (CLion's bundled MinGW-w64 GCC, or your modern GCC/MSVC) is selected with CMake + Ninja detected.
3. In **Settings → Build, Execution, Deployment → CMake**, select your preferred profile (e.g., `Debug`, `Release`, or the presets `clion-mingw-debug` / `clion-mingw-release` from `CMakePresets.json`).
4. Use CLion's **top-right Run/Debug dropdown** to switch between:
   - **`budget_optimizer`** — Compiles and runs the **C++ Terminal version** (`--mode demo`), with full CLion breakpoint debugging.
   - **`budget_optimizer_tests`** — Compiles and runs all CSE 221 C++ unit tests (`test_algorithms.cpp`).
   - **`BudgetOptimizer_UI`** — Runs a **Before launch** CMake build of `budget_optimizer`, then executes `frontend/launch-desktop.ps1` to open the **Electron Desktop UI** using the freshly compiled C++ binary.
   - **`Build_Standalone_EXE`** — Runs a **Before launch** CMake build of `budget_optimizer`, then executes `frontend/build-exe.ps1` to package a fresh portable **`release\BudgetOptimizer.exe`**.

> **Tip:** If CLion shows cached CMake configurations from an earlier reload, click **Tools → CMake → Reload CMake Project** so the old custom-target entries disappear cleanly.

### Alternative: Open `backend/` Standalone in CLion
If you only want to work on pure C++ without Node/Electron targets, open **`BudgetOptimizer/backend/CMakeLists.txt`** directly (`budget_optimizer` and `budget_optimizer_tests` remain 100% standalone).

### Building from VS Code or Terminal (Windows)
If CLion 2026.1.1 is installed (using `backend/CMakePresets.json`):
```powershell
cd backend
cmake --preset clion-mingw-release
cmake --build --preset clion-mingw-release
ctest --test-dir cmake-build-release --output-on-failure
.\cmake-build-release\budget_optimizer.exe --mode demo
```
If using your own compiler on `PATH` (not CLion's preset path):
```powershell
cd backend
cmake -B cmake-build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release
ctest --test-dir cmake-build-release --output-on-failure
```

---

## 4. Running the Standalone Desktop `.exe` (Recommended)

A ready-to-run portable Windows desktop executable is pre-built at:
- **`release\BudgetOptimizer.exe`**

1. Double-click **`release\BudgetOptimizer.exe`** in Windows Explorer (no terminal, Node.js, Vite, or web browser required).
2. A native dark-mode desktop window opens automatically. Electron's main process (`frontend/electron/main.cjs`) communicates directly with the bundled C++17 `budget_optimizer.exe` (`resources\bin\budget_optimizer.exe` + `libwinpthread-1.dll`) over Electron IPC (`ipcMain` / `ipcRenderer`).
3. Verify the top-right status pill displays **`C++17 Binary Ready`**.

*(An unpacked copy is also generated at `release\win-unpacked\BudgetOptimizer.exe` for instant startup without extraction.)*

---

## 5. Rebuilding `BudgetOptimizer.exe` After Editing C++ in CLion

- **From CLion (One Click):** Select **`Build_Standalone_EXE`** in CLion's top-right Run dropdown and click **Run (▶)** (builds `budget_optimizer` first via its Before-launch CMake task, then outputs **`release\BudgetOptimizer.exe`**).
- **Or via Terminal:**
  ```powershell
  cmake --preset clion-mingw-release
  cmake --build --preset clion-mingw-release --target budget_optimizer
  cd frontend
  npm run electron:build
  ```

---

## 6. Optional: Running in Developer / Browser Mode

If you want hot-reloading while editing the React UI or Electron shell:
- **Electron dev preview (no packaging):**
  ```powershell
  cd frontend
  npm run electron
  ```
- **Browser dev mode (`http://localhost:5173` + Node HTTP bridge `127.0.0.1:3001`):**
  ```powershell
  cd frontend
  npm start
  ```

---

## 7. Troubleshooting

| Issue | Cause | Fix |
|---|---|---|
| `npm.ps1 cannot be loaded because running scripts is disabled` | Windows PowerShell default ExecutionPolicy | Run `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned -Force`, or use `npm.cmd install` / `npm.cmd run electron:build`. |
| `C++17` compile errors in terminal (`std::filesystem` / flags) | Old `C:\MinGW\bin` (GCC 6.3.0) is ahead on `PATH` | Use `cmake --preset clion-mingw-release` or point `-DCMAKE_CXX_COMPILER` to CLion's GCC 15.2.0 or WinLibs MinGW-w64. |
| Executable exits immediately with `0xc0000135` | Missing `libwinpthread-1.dll` at runtime | Already solved in `backend/CMakeLists.txt`: CMake links `libgcc`/`libstdc++` statically and copies `libwinpthread-1.dll` next to `.exe` on build. Re-run `cmake --build`. |
| `electron:build` fails because `budget_optimizer.exe` is missing | C++ Release build has not been compiled yet | Run `cmake --preset clion-mingw-release` and `cmake --build --preset clion-mingw-release` in `backend/` first. |
| Desktop app shows `C++ Bridge Offline` | C++ binary not found in `resources\bin\` | Rebuild `backend/` in Release mode, then re-run `cd frontend && npm run electron:build`. |
| Port `3001` or `5173` already in use (browser dev mode) | Previous dev server still running | Close the previous terminal or set `BRIDGE_PORT=3002` when running `server.mjs`. |
