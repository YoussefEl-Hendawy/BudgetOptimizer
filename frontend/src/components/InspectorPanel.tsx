import React, { useState } from 'react';
import { ComparisonReport, StepTrace } from '../types';

interface InspectorPanelProps {
  report: ComparisonReport;
}

export const InspectorPanel: React.FC<InspectorPanelProps> = ({ report }) => {
  const [traceSource, setTraceSource] = useState<string>('dp_01_bottom_up');

  const dpAlgo = report.algorithmResults.find(
    (a) => a.algorithmId === 'dp_01_bottom_up'
  );
  const dpSnap = dpAlgo?.dpTable;

  let activeSteps: StepTrace[] = [];
  if (traceSource === 'sorting') {
    activeSteps = report.sortingBenchmark.trace;
  } else if (traceSource === 'binary_search') {
    activeSteps = report.binarySearchResult.searchSteps;
  } else if (traceSource === 'mst') {
    activeSteps = report.mstResult.steps;
  } else {
    activeSteps =
      report.algorithmResults.find((a) => a.algorithmId === traceSource)?.steps ||
      [];
  }

  const maxDpCell =
    dpSnap && dpSnap.values.length > 0
      ? Math.max(...dpSnap.values.flatMap((row) => row), 1)
      : 1;

  return (
    <div className="space-y-6">
      {/* Sorting Algorithm Benchmark */}
      <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4">
          <div className="flex items-center justify-between mb-2">
            <span className="text-xs font-semibold uppercase tracking-wider text-cyan-400">
              Custom Merge Sort (Divide & Conquer)
            </span>
            <span className="text-[11px] font-mono text-slate-400">
              {report.sortingBenchmark.mergeSortComplexity}
            </span>
          </div>
          <div className="grid grid-cols-3 gap-3 mt-3">
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-[11px] text-slate-400">Runtime</div>
              <div className="text-sm font-mono font-bold text-slate-100">
                {report.sortingBenchmark.mergeSortTimeUs.toFixed(1)} µs
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-[11px] text-slate-400">Comparisons</div>
              <div className="text-sm font-mono font-bold text-slate-100">
                {report.sortingBenchmark.mergeSortComparisons}
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-[11px] text-slate-400">Array Writes</div>
              <div className="text-sm font-mono font-bold text-slate-100">
                {report.sortingBenchmark.mergeSortWrites}
              </div>
            </div>
          </div>
        </div>

        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4">
          <div className="flex items-center justify-between mb-2">
            <span className="text-xs font-semibold uppercase tracking-wider text-violet-400">
              Randomized QuickSort (Las Vegas)
            </span>
            <span className="text-[11px] font-mono text-slate-400">
              {report.sortingBenchmark.quickSortComplexity}
            </span>
          </div>
          <div className="grid grid-cols-3 gap-3 mt-3">
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-[11px] text-slate-400">Runtime</div>
              <div className="text-sm font-mono font-bold text-slate-100">
                {report.sortingBenchmark.quickSortTimeUs.toFixed(1)} µs
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-[11px] text-slate-400">Comparisons</div>
              <div className="text-sm font-mono font-bold text-slate-100">
                {report.sortingBenchmark.quickSortComparisons}
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-[11px] text-slate-400">Swaps</div>
              <div className="text-sm font-mono font-bold text-slate-100">
                {report.sortingBenchmark.quickSortSwaps}
              </div>
            </div>
          </div>
        </div>
      </div>

      {/* 0/1 Knapsack DP Table Heatmap Snapshot */}
      {dpSnap && dpSnap.values.length > 0 && (
        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
          <div className="flex flex-wrap items-center justify-between gap-2 mb-4">
            <div>
              <h3 className="text-sm font-semibold text-slate-100">
                0/1 Knapsack DP Table Inspector (dp[i][b])
              </h3>
              <p className="text-xs text-slate-400">
                Full table size: {dpSnap.fullRows} rows × {dpSnap.fullCols} capacity columns (step = ${dpSnap.unitStep}M). Showing sampled capacities.
              </p>
            </div>
          </div>

          <div className="overflow-x-auto">
            <table className="w-full text-xs font-mono border-collapse">
              <thead>
                <tr>
                  <th className="py-2 px-3 text-left text-slate-400 border-b border-slate-800 sticky left-0 bg-slate-900">
                    Item Prefix (i)
                  </th>
                  {dpSnap.colBudgets.map((b, idx) => (
                    <th
                      key={idx}
                      className="py-2 px-2.5 text-right text-slate-400 border-b border-slate-800"
                    >
                      ${b.toFixed(0)}M
                    </th>
                  ))}
                </tr>
              </thead>
              <tbody>
                {dpSnap.values.map((row, rIdx) => (
                  <tr key={rIdx} className="border-b border-slate-800/50">
                    <td className="py-2 px-3 text-left font-sans text-slate-200 sticky left-0 bg-slate-900/95 truncate max-w-[190px]">
                      {dpSnap.rowLabels[rIdx]}
                    </td>
                    {row.map((val, cIdx) => {
                      const intensity = val / maxDpCell;
                      return (
                        <td
                          key={cIdx}
                          className="py-2 px-2.5 text-right transition"
                          style={{
                            backgroundColor: `rgba(6, 182, 212, ${
                              intensity * 0.35
                            })`,
                            color: intensity > 0.7 ? '#ecfeff' : '#cbd5e1',
                          }}
                        >
                          {val.toFixed(0)}
                        </td>
                      );
                    })}
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      )}

      {/* Step-by-Step Execution Trace */}
      <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
        <div className="flex flex-wrap items-center justify-between gap-3 mb-4">
          <div>
            <h3 className="text-sm font-semibold text-slate-100">
              Step-by-Step Execution Trace
            </h3>
            <p className="text-xs text-slate-400">
              Inspect exact decisions emitted by the C++ backend algorithms.
            </p>
          </div>
          <select
            value={traceSource}
            onChange={(e) => setTraceSource(e.target.value)}
            className="px-3 py-2 rounded-xl bg-slate-950 border border-slate-700 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
          >
            {report.algorithmResults.map((a) => (
              <option key={a.algorithmId} value={a.algorithmId}>
                {a.algorithmName}
              </option>
            ))}
            <option value="sorting">Merge Sort & QuickSort Trace</option>
            <option value="binary_search">Binary Search Sensitivity Probes</option>
            {report.mstResult.enabled && (
              <option value="mst">
                Infrastructure MST ({report.mstResult.algorithmUsed})
              </option>
            )}
          </select>
        </div>

        <div className="space-y-2 max-h-96 overflow-y-auto pr-1">
          {activeSteps.length === 0 ? (
            <p className="text-xs text-slate-500">No steps recorded for this view.</p>
          ) : (
            activeSteps.map((st, idx) => {
              const isPositive =
                st.action.includes('SELECT') ||
                st.action.includes('PICK') ||
                st.action.includes('ADD') ||
                st.action === 'BS_FEASIBLE';
              const isSkip =
                st.action.includes('SKIP') || st.action === 'BS_TOO_LOW';
              return (
                <div
                  key={idx}
                  className="flex flex-col sm:flex-row sm:items-center justify-between gap-2 px-3.5 py-2.5 rounded-xl bg-slate-950/70 border border-slate-800/80 text-xs"
                >
                  <div className="flex items-start sm:items-center gap-2.5">
                    <span className="font-mono text-[11px] text-slate-500 w-7 shrink-0">
                      #{st.stepIndex}
                    </span>
                    <span
                      className={`px-2 py-0.5 rounded font-mono text-[10px] font-semibold shrink-0 ${
                        isPositive
                          ? 'bg-emerald-500/15 text-emerald-300 border border-emerald-500/30'
                          : isSkip
                          ? 'bg-amber-500/15 text-amber-300 border border-amber-500/30'
                          : 'bg-cyan-500/15 text-cyan-300 border border-cyan-500/30'
                      }`}
                    >
                      {st.action}
                    </span>
                    <span className="text-slate-200">{st.detail}</span>
                  </div>
                  <div className="flex items-center gap-3 font-mono text-[11px] text-slate-400 shrink-0 pl-9 sm:pl-0">
                    <span>Rem: ${st.budgetRemaining.toFixed(1)}M</span>
                    <span className="text-cyan-300">
                      Cum: {st.cumulativeBenefit.toFixed(1)}
                    </span>
                  </div>
                </div>
              );
            })
          )}
        </div>
      </div>
    </div>
  );
};
