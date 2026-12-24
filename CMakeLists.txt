cmake_minimum_required(VERSION 3.16)
project(BudgetOptimizerWorkspace VERSION 1.0.0 LANGUAGES CXX)

# Include the standalone C++17 backend (backend/CMakeLists.txt also builds standalone)
enable_testing()
add_subdirectory(backend)
