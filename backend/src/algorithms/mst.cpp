#include "algorithms/mst.hpp"
#include "algorithms/sorting.hpp"
#include "engine/timer.hpp"

#include <sstream>

namespace bo {

DisjointSetUnion::DisjointSetUnion(int n) : parent_(n, 0), rank_(n, 0) {
    for (int i = 0; i < n; ++i) {
        parent_[i] = i;
    }
}

int DisjointSetUnion::find(int x, std::uint64_t& opsCount) {
    ++opsCount;
    if (parent_[x] != x) {
        parent_[x] = find(parent_[x], opsCount);
    }
    return parent_[x];
}

bool DisjointSetUnion::unite(int a, int b, std::uint64_t& opsCount) {
    const int ra = find(a, opsCount);
    const int rb = find(b, opsCount);
    if (ra == rb) {
        return false;
    }
    ++opsCount;
    if (rank_[ra] < rank_[rb]) {
        parent_[ra] = rb;
    } else if (rank_[ra] > rank_[rb]) {
        parent_[rb] = ra;
    } else {
        parent_[rb] = ra;
        ++rank_[ra];
    }
    return true;
}

namespace {

struct PrimHeapItem {
    int toIdx = -1;
    int fromNodeId = -1;
    int toNodeId = -1;
    double cost = 0.0;
    std::string label;
};

/**
 * @brief Custom Binary Min-Heap implemented from scratch (no std::priority_queue).
 */
class CustomMinHeap {
public:
    bool empty() const { return data_.empty(); }

    void push(const PrimHeapItem& item, std::uint64_t& opsCount) {
        data_.push_back(item);
        siftUp(static_cast<int>(data_.size()) - 1, opsCount);
    }

    PrimHeapItem pop(std::uint64_t& opsCount) {
        PrimHeapItem top = data_[0];
        data_[0] = data_.back();
        data_.pop_back();
        if (!data_.empty()) {
            siftDown(0, opsCount);
        }
        return top;
    }

private:
    std::vector<PrimHeapItem> data_;

    void swapItems(int i, int j) {
        PrimHeapItem tmp = data_[i];
        data_[i] = data_[j];
        data_[j] = tmp;
    }

    void siftUp(int idx, std::uint64_t& opsCount) {
        while (idx > 0) {
            ++opsCount;
            const int parent = (idx - 1) / 2;
            if (data_[idx].cost < data_[parent].cost) {
                swapItems(idx, parent);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(int idx, std::uint64_t& opsCount) {
        const int n = static_cast<int>(data_.size());
        while (true) {
            int smallest = idx;
            const int left = 2 * idx + 1;
            const int right = 2 * idx + 2;
            ++opsCount;
            if (left < n && data_[left].cost < data_[smallest].cost) {
                smallest = left;
            }
            if (right < n && data_[right].cost < data_[smallest].cost) {
                smallest = right;
            }
            if (smallest != idx) {
                swapItems(idx, smallest);
                idx = smallest;
            } else {
                break;
            }
        }
    }
};

int findNodeIndex(const std::vector<InfrastructureNode>& nodes, int nodeId) {
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].id == nodeId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

} // namespace

MSTResult solveInfrastructureMST(
    const std::vector<InfrastructureNode>& nodes,
    const std::vector<InfrastructureEdge>& edges,
    double totalBudget,
    const std::string& algorithmName
) {
    MSTResult res;
    res.enabled = true;
    res.algorithmUsed = (algorithmName == "prim") ? "Prim" : "Kruskal";

    BenchmarkTimer timer;

    const int V = static_cast<int>(nodes.size());
    if (V <= 1) {
        res.connected = true;
        res.totalBaselineCost = 0.0;
        res.remainingBudgetForProjects = totalBudget;
        res.executionTimeUs = timer.elapsedMicroseconds();
        return res;
    }

    if (res.algorithmUsed == "Kruskal") {
        std::vector<InfrastructureEdge> sortedEdges = edges;
        mergeSortEdges(sortedEdges, res.operationsCount);
        DisjointSetUnion dsu(V);

        int edgesChosen = 0;
        int stepIdx = 0;
        for (std::size_t i = 0; i < sortedEdges.size(); ++i) {
            const InfrastructureEdge& e = sortedEdges[i];
            const int u = findNodeIndex(nodes, e.fromId);
            const int v = findNodeIndex(nodes, e.toId);
            if (u == -1 || v == -1) continue;

            StepTrace st;
            st.stepIndex = ++stepIdx;
            if (dsu.unite(u, v, res.operationsCount)) {
                res.edgeFromIds.push_back(e.fromId);
                res.edgeToIds.push_back(e.toId);
                res.edgeCosts.push_back(e.cost);
                res.edgeLabels.push_back(e.label);
                res.totalBaselineCost += e.cost;
                ++edgesChosen;

                st.action = "MST_ADD";
                std::ostringstream oss;
                oss << "Kruskal added link '" << (e.label.empty() ? "Edge" : e.label)
                    << "' (" << e.fromId << " <-> " << e.toId << ", Cost=" << e.cost << ").";
                st.detail = oss.str();
                st.cumulativeBenefit = res.totalBaselineCost;
                res.steps.push_back(st);

                if (edgesChosen == V - 1) {
                    break;
                }
            } else {
                st.action = "MST_CYCLE_SKIP";
                std::ostringstream oss;
                oss << "Skipped link (" << e.fromId << " <-> " << e.toId
                    << ", Cost=" << e.cost << ") — creates cycle.";
                st.detail = oss.str();
                st.cumulativeBenefit = res.totalBaselineCost;
                res.steps.push_back(st);
            }
        }
        res.connected = (edgesChosen == V - 1);
    } else {
        // Prim's Algorithm using adjacency list + custom Binary Min-Heap
        struct AdjEntry {
            int toIdx;
            int fromId;
            int toId;
            double cost;
            std::string label;
        };
        std::vector<std::vector<AdjEntry>> adj(V);
        for (std::size_t i = 0; i < edges.size(); ++i) {
            const int u = findNodeIndex(nodes, edges[i].fromId);
            const int v = findNodeIndex(nodes, edges[i].toId);
            if (u == -1 || v == -1 || u == v) continue;
            adj[u].push_back({v, edges[i].fromId, edges[i].toId, edges[i].cost, edges[i].label});
            adj[v].push_back({u, edges[i].toId, edges[i].fromId, edges[i].cost, edges[i].label});
        }

        std::vector<char> inMST(V, 0);
        CustomMinHeap heap;
        inMST[0] = 1;
        int visitedCount = 1;
        for (std::size_t k = 0; k < adj[0].size(); ++k) {
            const AdjEntry& ae = adj[0][k];
            heap.push({ae.toIdx, ae.fromId, ae.toId, ae.cost, ae.label}, res.operationsCount);
        }

        int stepIdx = 0;
        while (!heap.empty() && visitedCount < V) {
            const PrimHeapItem cur = heap.pop(res.operationsCount);
            if (inMST[cur.toIdx]) {
                continue;
            }
            inMST[cur.toIdx] = 1;
            ++visitedCount;

            res.edgeFromIds.push_back(cur.fromNodeId);
            res.edgeToIds.push_back(cur.toNodeId);
            res.edgeCosts.push_back(cur.cost);
            res.edgeLabels.push_back(cur.label);
            res.totalBaselineCost += cur.cost;

            StepTrace st;
            st.stepIndex = ++stepIdx;
            st.action = "MST_ADD";
            std::ostringstream oss;
            oss << "Prim connected hub " << cur.toNodeId << " from " << cur.fromNodeId
                << " via '" << (cur.label.empty() ? "Edge" : cur.label)
                << "' (Cost=" << cur.cost << ").";
            st.detail = oss.str();
            st.cumulativeBenefit = res.totalBaselineCost;
            res.steps.push_back(st);

            for (std::size_t k = 0; k < adj[cur.toIdx].size(); ++k) {
                const AdjEntry& ae = adj[cur.toIdx][k];
                if (!inMST[ae.toIdx]) {
                    heap.push({ae.toIdx, ae.fromId, ae.toId, ae.cost, ae.label}, res.operationsCount);
                }
            }
        }
        res.connected = (visitedCount == V);
    }

    res.remainingBudgetForProjects = totalBudget - res.totalBaselineCost;
    if (res.remainingBudgetForProjects < 0.0) {
        res.remainingBudgetForProjects = 0.0;
    }
    res.executionTimeUs = timer.elapsedMicroseconds();
    return res;
}

} // namespace bo
