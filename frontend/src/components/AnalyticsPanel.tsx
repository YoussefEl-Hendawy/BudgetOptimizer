import React from 'react';
import {
  ComparisonReport,
  InfrastructureEdge,
  InfrastructureNode,
} from '../types';
import {
  InfrastructureMSTGraph,
  MonteCarloHistogram,
  ScalingComplexityChart,
  SensitivityLineChart,
} from './Charts';

interface AnalyticsPanelProps {
  report: ComparisonReport;
  infraNodes: InfrastructureNode[];
  infraEdges: InfrastructureEdge[];
}

export const AnalyticsPanel: React.FC<AnalyticsPanelProps> = ({
  report,
  infraNodes,
  infraEdges,
}) => {
  return (
    <div className="space-y-6">
      <div className="grid grid-cols-1 xl:grid-cols-2 gap-6">
        {/* Empirical Complexity Scaling */}
        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
          <div className="mb-3">
            <h3 className="text-sm font-semibold text-slate-100">
              NP-Hardness & Pseudo-Polynomial Scaling
            </h3>
            <p className="text-xs text-slate-400">
              Empirical C++ benchmark contrasting O(n · B) 0/1 DP growth against O(n log n) Greedy as projects & capacity scale.
            </p>
          </div>
          <ScalingComplexityChart points={report.scalingBenchmark} />
        </div>

        {/* Binary Search Sensitivity Analysis */}
        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
          <div className="flex items-start justify-between gap-2 mb-3">
            <div>
              <h3 className="text-sm font-semibold text-slate-100">
                Binary Search Budget Sensitivity
              </h3>
              <p className="text-xs text-slate-400">
                Finds minimum budget B* achieving target benefit ({report.binarySearchResult.targetBenefit.toFixed(0)} pts) in {report.binarySearchResult.iterations} probes.
              </p>
            </div>
            <span
              className={`px-2.5 py-1 rounded-full text-[11px] font-mono shrink-0 ${
                report.binarySearchResult.achievable
                  ? 'bg-cyan-500/15 text-cyan-300 border border-cyan-500/30'
                  : 'bg-rose-500/15 text-rose-300 border border-rose-500/30'
              }`}
            >
              {report.binarySearchResult.achievable
                ? `Min B* = $${report.binarySearchResult.minimumBudgetRequired.toFixed(1)}M`
                : 'Target Unreachable'}
            </span>
          </div>
          <SensitivityLineChart bs={report.binarySearchResult} />
        </div>
      </div>

      {/* Monte Carlo Risk Stress Test */}
      <div className="grid grid-cols-1 xl:grid-cols-2 gap-6">
        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
          <div className="flex items-center justify-between mb-3">
            <div>
              <h3 className="text-sm font-semibold text-slate-100">
                Monte Carlo Stress Test — 0/1 DP Portfolio
              </h3>
              <p className="text-xs text-slate-400">
                {report.monteCarloDP.trials.toLocaleString()} randomized overrun & benefit simulations ({report.monteCarloDP.executionTimeUs.toFixed(1)} µs)
              </p>
            </div>
            <span className="px-2.5 py-1 rounded-full text-xs font-mono bg-cyan-500/15 text-cyan-300 border border-cyan-500/30">
              {report.monteCarloDP.withinBudgetProbabilityPct.toFixed(1)}% Within Budget
            </span>
          </div>
          <div className="grid grid-cols-3 gap-2 mb-3 text-xs">
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-slate-400 text-[11px]">Mean Cost</div>
              <div className="font-mono font-bold text-slate-100">
                ${report.monteCarloDP.meanSimulatedCost.toFixed(1)}M
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-slate-400 text-[11px]">Max Cost</div>
              <div className="font-mono font-bold text-amber-300">
                ${report.monteCarloDP.maxObservedCost.toFixed(1)}M
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-slate-400 text-[11px]">Expected Overrun</div>
              <div className="font-mono font-bold text-slate-100">
                +{report.monteCarloDP.expectedCostOverrunPct.toFixed(1)}%
              </div>
            </div>
          </div>
          <MonteCarloHistogram mc={report.monteCarloDP} accentColor="#22d3ee" />
        </div>

        <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
          <div className="flex items-center justify-between mb-3">
            <div>
              <h3 className="text-sm font-semibold text-slate-100">
                Monte Carlo Stress Test — Greedy 0/1 Portfolio
              </h3>
              <p className="text-xs text-slate-400">
                Compares risk resilience when Greedy leaves slack vs DP tighter packing
              </p>
            </div>
            <span className="px-2.5 py-1 rounded-full text-xs font-mono bg-amber-500/15 text-amber-300 border border-amber-500/30">
              {report.monteCarloGreedy.withinBudgetProbabilityPct.toFixed(1)}% Within Budget
            </span>
          </div>
          <div className="grid grid-cols-3 gap-2 mb-3 text-xs">
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-slate-400 text-[11px]">Mean Cost</div>
              <div className="font-mono font-bold text-slate-100">
                ${report.monteCarloGreedy.meanSimulatedCost.toFixed(1)}M
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-slate-400 text-[11px]">Max Cost</div>
              <div className="font-mono font-bold text-amber-300">
                ${report.monteCarloGreedy.maxObservedCost.toFixed(1)}M
              </div>
            </div>
            <div className="p-2.5 rounded-xl bg-slate-950 border border-slate-800">
              <div className="text-slate-400 text-[11px]">Expected Overrun</div>
              <div className="font-mono font-bold text-slate-100">
                +{report.monteCarloGreedy.expectedCostOverrunPct.toFixed(1)}%
              </div>
            </div>
          </div>
          <MonteCarloHistogram mc={report.monteCarloGreedy} accentColor="#f59e0b" />
        </div>
      </div>

      {/* Infrastructure MST Network Visualizer */}
      <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
        <div className="flex flex-wrap items-center justify-between gap-3 mb-4">
          <div>
            <h3 className="text-sm font-semibold text-slate-100">
              Infrastructure Network Mode (Minimum Spanning Tree)
            </h3>
            <p className="text-xs text-slate-400">
              {report.mstResult.enabled
                ? `${report.mstResult.algorithmUsed}'s MST connected all regional hubs for $${report.mstResult.totalBaselineCost.toFixed(1)}M, leaving $${report.mstResult.remainingBudgetForProjects.toFixed(1)}M for projects.`
                : 'Enable Infrastructure MST Mode in the left panel to compute baseline regional connectivity before project allocation.'}
            </p>
          </div>
          {report.mstResult.enabled && (
            <span className="px-3 py-1 rounded-full text-xs font-mono bg-emerald-500/15 text-emerald-300 border border-emerald-500/30">
              {report.mstResult.algorithmUsed} · {report.mstResult.executionTimeUs.toFixed(1)} µs ·{' '}
              {report.mstResult.operationsCount} ops
            </span>
          )}
        </div>

        <div className="grid grid-cols-1 lg:grid-cols-2 gap-6 items-center">
          <div className="bg-slate-950/70 border border-slate-800 rounded-xl p-3">
            <InfrastructureMSTGraph
              nodes={infraNodes}
              allEdges={infraEdges}
              mstResult={report.mstResult}
            />
          </div>

          <div className="space-y-2">
            <h4 className="text-xs font-semibold uppercase tracking-wider text-slate-400">
              Selected Backbone Links ({report.mstResult.edges.length})
            </h4>
            {!report.mstResult.enabled ? (
              <p className="text-xs text-slate-500">
                MST is currently disabled. Toggle it on in the left sidebar to reserve minimum connectivity cost.
              </p>
            ) : report.mstResult.edges.length === 0 ? (
              <p className="text-xs text-slate-500">No MST links in this scenario.</p>
            ) : (
              report.mstResult.edges.map((e, i) => (
                <div
                  key={i}
                  className="flex items-center justify-between px-3 py-2 rounded-xl bg-slate-950 border border-slate-800 text-xs"
                >
                  <span className="text-slate-200 font-medium">
                    {e.label || `Link H${e.fromId} ↔ H${e.toId}`}{' '}
                    <span className="text-slate-500 font-mono">
                      (H{e.fromId} ↔ H{e.toId})
                    </span>
                  </span>
                  <span className="font-mono text-cyan-300 font-semibold">
                    ${e.cost.toFixed(1)}M
                  </span>
                </div>
              ))
            )}
          </div>
        </div>
      </div>
    </div>
  );
};
