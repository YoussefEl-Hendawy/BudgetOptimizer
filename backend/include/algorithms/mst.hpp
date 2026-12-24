#ifndef BUDGET_OPTIMIZER_ALGORITHMS_MST_HPP
#define BUDGET_OPTIMIZER_ALGORITHMS_MST_HPP

#include "models/allocation_result.hpp"
#include "models/project.hpp"

#include <string>
#include <vector>

namespace bo {

/**
 * @brief Custom Disjoint Set Union (Union-Find) with path compression & union by rank.
 */
class DisjointSetUnion {
public:
    explicit DisjointSetUnion(int n);

    int find(int x, std::uint64_t& opsCount);
    bool unite(int a, int b, std::uint64_t& opsCount);

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
};

/**
 * @brief Minimum Spanning Tree solver (Kruskal's or Prim's implemented from scratch).
 *
 * Used in Infrastructure Network Mode to determine the minimum baseline cost to
 * connect all regional hubs before allocating remaining budget to initiatives.
 *
 * Kruskal Time Complexity: O(E log E) via custom Merge Sort + Union-Find
 * Prim Time Complexity:    O((V + E) log V) via custom Binary Min-Heap
 */
MSTResult solveInfrastructureMST(
    const std::vector<InfrastructureNode>& nodes,
    const std::vector<InfrastructureEdge>& edges,
    double totalBudget,
    const std::string& algorithmName
);

} // namespace bo

#endif // BUDGET_OPTIMIZER_ALGORITHMS_MST_HPP
