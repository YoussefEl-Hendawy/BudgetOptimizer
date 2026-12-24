cmake_minimum_required(VERSION 3.16)
project(BudgetOptimizerBackend VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings for clean, disciplined C++
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Core algorithms and engine library (pure C++17, zero external dependencies)
add_library(budget_optimizer_core STATIC
    src/algorithms/prng.cpp
    src/algorithms/sorting.cpp
    src/algorithms/dp_knapsack.cpp
    src/algorithms/greedy_allocator.cpp
    src/algorithms/binary_search.cpp
    src/algorithms/monte_carlo.cpp
    src/algorithms/mst.cpp
    src/engine/json_codec.cpp
    src/engine/optimizer_engine.cpp
)

target_include_directories(budget_optimizer_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Standalone CLI / JSON API executable
add_executable(budget_optimizer
    main.cpp
)

target_link_libraries(budget_optimizer
    PRIVATE
        budget_optimizer_core
)

if(MINGW)
    target_link_options(budget_optimizer PRIVATE -static-libgcc -static-libstdc++)
    get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    if(EXISTS "${MINGW_BIN_DIR}/libwinpthread-1.dll")
        add_custom_command(TARGET budget_optimizer POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${MINGW_BIN_DIR}/libwinpthread-1.dll"
                "$<TARGET_FILE_DIR:budget_optimizer>/libwinpthread-1.dll"
        )
    endif()
endif()

# Unit and verification test suite
enable_testing()
add_executable(budget_optimizer_tests
    tests/test_algorithms.cpp
)

target_link_libraries(budget_optimizer_tests
    PRIVATE
        budget_optimizer_core
)

if(MINGW)
    target_link_options(budget_optimizer_tests PRIVATE -static-libgcc -static-libstdc++)
    if(EXISTS "${MINGW_BIN_DIR}/libwinpthread-1.dll")
        add_custom_command(TARGET budget_optimizer_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${MINGW_BIN_DIR}/libwinpthread-1.dll"
                "$<TARGET_FILE_DIR:budget_optimizer_tests>/libwinpthread-1.dll"
        )
    endif()
endif()

add_test(NAME BudgetOptimizerUnitTests COMMAND budget_optimizer_tests)
