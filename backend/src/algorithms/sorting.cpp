#include "algorithms/sorting.hpp"
#include "engine/timer.hpp"

#include <cmath>
#include <sstream>

namespace bo {

bool projectComesBefore(const Project& a, const Project& b, SortCriterion criterion) {
    constexpr double kEps = 1e-12;
    switch (criterion) {
        case SortCriterion::ROI_DESC: {
            const double ra = a.benefitToCostRatio();
            const double rb = b.benefitToCostRatio();
            if (std::fabs(ra - rb) > kEps) {
                return ra > rb;
            }
            if (std::fabs(a.expectedBenefit - b.expectedBenefit) > kEps) {
                return a.expectedBenefit > b.expectedBenefit;
            }
            return a.id < b.id;
        }
        case SortCriterion::BENEFIT_DESC: {
            if (std::fabs(a.expectedBenefit - b.expectedBenefit) > kEps) {
                return a.expectedBenefit > b.expectedBenefit;
            }
            return a.cost < b.cost;
        }
        case SortCriterion::COST_ASC: {
            if (std::fabs(a.cost - b.cost) > kEps) {
                return a.cost < b.cost;
            }
            return a.expectedBenefit > b.expectedBenefit;
        }
        case SortCriterion::PRIORITY_DESC: {
            if (a.priority != b.priority) {
                return a.priority > b.priority;
            }
            return a.benefitToCostRatio() > b.benefitToCostRatio();
        }
    }
    return a.id < b.id;
}

std::string sortCriterionToString(SortCriterion criterion) {
    switch (criterion) {
        case SortCriterion::ROI_DESC:     return "ROI (Benefit / Cost Descending)";
        case SortCriterion::BENEFIT_DESC: return "Expected Benefit (Descending)";
        case SortCriterion::COST_ASC:     return "Cost (Ascending)";
        case SortCriterion::PRIORITY_DESC:return "Priority (Descending)";
    }
    return "ROI (Benefit / Cost Descending)";
}

SortCriterion parseSortCriterion(const std::string& name) {
    if (name == "benefit" || name == "BENEFIT_DESC") {
        return SortCriterion::BENEFIT_DESC;
    }
    if (name == "cost" || name == "COST_ASC") {
        return SortCriterion::COST_ASC;
    }
    if (name == "priority" || name == "PRIORITY_DESC") {
        return SortCriterion::PRIORITY_DESC;
    }
    return SortCriterion::ROI_DESC;
}

namespace {

void mergeProjectRanges(
    std::vector<Project>& arr,
    std::vector<Project>& buffer,
    int left,
    int mid,
    int right,
    SortCriterion criterion,
    SortMetrics& metrics,
    bool captureTrace
) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        ++metrics.comparisons;
        if (projectComesBefore(arr[i], arr[j], criterion)) {
            buffer[k++] = arr[i++];
        } else {
            buffer[k++] = arr[j++];
        }
        ++metrics.movesOrSwaps;
    }

    while (i <= mid) {
        buffer[k++] = arr[i++];
        ++metrics.movesOrSwaps;
    }

    while (j <= right) {
        buffer[k++] = arr[j++];
        ++metrics.movesOrSwaps;
    }

    for (int idx = left; idx <= right; ++idx) {
        arr[idx] = buffer[idx];
        ++metrics.movesOrSwaps;
    }

    if (captureTrace && metrics.trace.size() < 40) {
        StepTrace st;
        st.stepIndex = static_cast<int>(metrics.trace.size()) + 1;
        st.action = "MERGE";
        std::ostringstream oss;
        oss << "Merged range [" << left << ".." << mid << "] + [" << (mid + 1) << ".." << right
            << "] -> top item '" << arr[left].name << "'";
        st.detail = oss.str();
        metrics.trace.push_back(st);
    }
}

void mergeSortRec(
    std::vector<Project>& arr,
    std::vector<Project>& buffer,
    int left,
    int right,
    SortCriterion criterion,
    SortMetrics& metrics,
    bool captureTrace
) {
    if (left >= right) {
        return;
    }
    const int mid = left + (right - left) / 2;
    mergeSortRec(arr, buffer, left, mid, criterion, metrics, captureTrace);
    mergeSortRec(arr, buffer, mid + 1, right, criterion, metrics, captureTrace);
    mergeProjectRanges(arr, buffer, left, mid, right, criterion, metrics, captureTrace);
}

void swapProjects(Project& a, Project& b, SortMetrics& metrics) {
    Project temp = a;
    a = b;
    b = temp;
    ++metrics.movesOrSwaps;
}

int randomizedPartition(
    std::vector<Project>& arr,
    int low,
    int high,
    SortCriterion criterion,
    Xorshift64PRNG& rng,
    SortMetrics& metrics,
    bool captureTrace
) {
    const int pivotIdx = rng.nextInt(low, high);
    swapProjects(arr[pivotIdx], arr[high], metrics);
    const Project pivot = arr[high];

    int i = low - 1;
    for (int j = low; j < high; ++j) {
        ++metrics.comparisons;
        if (projectComesBefore(arr[j], pivot, criterion)) {
            ++i;
            if (i != j) {
                swapProjects(arr[i], arr[j], metrics);
            }
        }
    }
    swapProjects(arr[i + 1], arr[high], metrics);
    const int finalPivotPos = i + 1;

    if (captureTrace && metrics.trace.size() < 40) {
        StepTrace st;
        st.stepIndex = static_cast<int>(metrics.trace.size()) + 1;
        st.action = "PIVOT";
        std::ostringstream oss;
        oss << "Random pivot '" << pivot.name << "' placed at rank " << finalPivotPos
            << " over [" << low << ".." << high << "]";
        st.detail = oss.str();
        metrics.trace.push_back(st);
    }

    return finalPivotPos;
}

void quickSortRec(
    std::vector<Project>& arr,
    int low,
    int high,
    SortCriterion criterion,
    Xorshift64PRNG& rng,
    SortMetrics& metrics,
    bool captureTrace
) {
    if (low >= high) {
        return;
    }
    const int p = randomizedPartition(arr, low, high, criterion, rng, metrics, captureTrace);
    quickSortRec(arr, low, p - 1, criterion, rng, metrics, captureTrace);
    quickSortRec(arr, p + 1, high, criterion, rng, metrics, captureTrace);
}

void mergeDoubleRanges(
    std::vector<double>& arr,
    std::vector<double>& buf,
    int left,
    int mid,
    int right,
    std::uint64_t& opsCount
) {
    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right) {
        ++opsCount;
        if (arr[i] <= arr[j]) {
            buf[k++] = arr[i++];
        } else {
            buf[k++] = arr[j++];
        }
    }
    while (i <= mid) {
        buf[k++] = arr[i++];
        ++opsCount;
    }
    while (j <= right) {
        buf[k++] = arr[j++];
        ++opsCount;
    }
    for (int idx = left; idx <= right; ++idx) {
        arr[idx] = buf[idx];
        ++opsCount;
    }
}

void mergeSortDoublesRec(
    std::vector<double>& arr,
    std::vector<double>& buf,
    int left,
    int right,
    std::uint64_t& opsCount
) {
    if (left >= right) {
        return;
    }
    const int mid = left + (right - left) / 2;
    mergeSortDoublesRec(arr, buf, left, mid, opsCount);
    mergeSortDoublesRec(arr, buf, mid + 1, right, opsCount);
    mergeDoubleRanges(arr, buf, left, mid, right, opsCount);
}

void mergeEdgeRanges(
    std::vector<InfrastructureEdge>& arr,
    std::vector<InfrastructureEdge>& buf,
    int left,
    int mid,
    int right,
    std::uint64_t& opsCount
) {
    int i = left;
    int j = mid + 1;
    int k = left;
    while (i <= mid && j <= right) {
        ++opsCount;
        if (arr[i].cost <= arr[j].cost) {
            buf[k++] = arr[i++];
        } else {
            buf[k++] = arr[j++];
        }
    }
    while (i <= mid) {
        buf[k++] = arr[i++];
        ++opsCount;
    }
    while (j <= right) {
        buf[k++] = arr[j++];
        ++opsCount;
    }
    for (int idx = left; idx <= right; ++idx) {
        arr[idx] = buf[idx];
        ++opsCount;
    }
}

void mergeSortEdgesRec(
    std::vector<InfrastructureEdge>& arr,
    std::vector<InfrastructureEdge>& buf,
    int left,
    int right,
    std::uint64_t& opsCount
) {
    if (left >= right) {
        return;
    }
    const int mid = left + (right - left) / 2;
    mergeSortEdgesRec(arr, buf, left, mid, opsCount);
    mergeSortEdgesRec(arr, buf, mid + 1, right, opsCount);
    mergeEdgeRanges(arr, buf, left, mid, right, opsCount);
}

} // namespace

SortMetrics mergeSortProjects(
    std::vector<Project>& projects,
    SortCriterion criterion,
    bool captureTrace
) {
    SortMetrics metrics;
    BenchmarkTimer timer;
    const int n = static_cast<int>(projects.size());
    if (n > 1) {
        std::vector<Project> buffer(projects.size());
        mergeSortRec(projects, buffer, 0, n - 1, criterion, metrics, captureTrace);
    }
    metrics.executionTimeUs = timer.elapsedMicroseconds();
    return metrics;
}

SortMetrics randomizedQuickSortProjects(
    std::vector<Project>& projects,
    SortCriterion criterion,
    Xorshift64PRNG& rng,
    bool captureTrace
) {
    SortMetrics metrics;
    BenchmarkTimer timer;
    const int n = static_cast<int>(projects.size());
    if (n > 1) {
        quickSortRec(projects, 0, n - 1, criterion, rng, metrics, captureTrace);
    }
    metrics.executionTimeUs = timer.elapsedMicroseconds();
    return metrics;
}

SortingBenchmark benchmarkSorters(
    const std::vector<Project>& projects,
    SortCriterion criterion,
    std::uint64_t seed
) {
    SortingBenchmark bench;
    bench.criterion = sortCriterionToString(criterion);

    std::vector<Project> copyMerge = projects;
    const SortMetrics mMetrics = mergeSortProjects(copyMerge, criterion, true);
    bench.mergeSortTimeUs = mMetrics.executionTimeUs;
    bench.mergeSortComparisons = mMetrics.comparisons;
    bench.mergeSortWrites = mMetrics.movesOrSwaps;

    std::vector<Project> copyQuick = projects;
    Xorshift64PRNG rng(seed);
    const SortMetrics qMetrics = randomizedQuickSortProjects(copyQuick, criterion, rng, true);
    bench.quickSortTimeUs = qMetrics.executionTimeUs;
    bench.quickSortComparisons = qMetrics.comparisons;
    bench.quickSortSwaps = qMetrics.movesOrSwaps;

    for (std::size_t i = 0; i < copyMerge.size(); ++i) {
        bench.rankedProjectIds.push_back(copyMerge[i].id);
    }

    // Include Merge Sort trace followed by QuickSort trace for inspection
    for (std::size_t i = 0; i < mMetrics.trace.size(); ++i) {
        bench.trace.push_back(mMetrics.trace[i]);
    }
    for (std::size_t i = 0; i < qMetrics.trace.size(); ++i) {
        StepTrace st = qMetrics.trace[i];
        st.stepIndex = static_cast<int>(bench.trace.size()) + 1;
        bench.trace.push_back(st);
    }

    return bench;
}

void mergeSortDoubles(std::vector<double>& values, std::uint64_t& opsCount) {
    const int n = static_cast<int>(values.size());
    if (n <= 1) {
        return;
    }
    std::vector<double> buffer(values.size());
    mergeSortDoublesRec(values, buffer, 0, n - 1, opsCount);
}

void mergeSortEdges(std::vector<InfrastructureEdge>& edges, std::uint64_t& opsCount) {
    const int n = static_cast<int>(edges.size());
    if (n <= 1) {
        return;
    }
    std::vector<InfrastructureEdge> buffer(edges.size());
    mergeSortEdgesRec(edges, buffer, 0, n - 1, opsCount);
}

} // namespace bo
