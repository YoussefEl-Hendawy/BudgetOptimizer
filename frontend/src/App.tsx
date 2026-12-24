import React, { useCallback, useEffect, useMemo, useState } from 'react';
import {
  Activity,
  AlertTriangle,
  BarChart3,
  Cpu,
  FolderKanban,
  Network,
  Play,
  SlidersHorizontal,
  Sparkles,
  Terminal,
} from 'lucide-react';
import { SCENARIO_PRESETS } from './presets';
import {
  ComparisonReport,
  OptimizationInput,
  SortAlgorithm,
  SortCriterion,
  MstAlgorithm,
} from './types';
import {
  AlgorithmComparisonChart,
  SectorDonutChart,
} from './components/Charts';
import { ProjectsPanel } from './components/ProjectsPanel';
import { InspectorPanel } from './components/InspectorPanel';
import { AnalyticsPanel } from './components/AnalyticsPanel';

type TabKey = 'overview' | 'projects' | 'inspector' | 'analytics';

export function App() {
  const [presetId, setPresetId] = useState<string>(SCENARIO_PRESETS[0].id);
  const [input, setInput] = useState<OptimizationInput>(() =>
    structuredClone(SCENARIO_PRESETS[0].input)
  );
  const [report, setReport] = useState<ComparisonReport | null>(null);
  const [selectedAlgoId, setSelectedAlgoId] = useState<string>('dp_01_bottom_up');
  const [activeTab, setActiveTab] = useState<TabKey>('overview');
  const [loading, setLoading] = useState<boolean>(false);
  const [error, setError] = useState<string | null>(null);
  const [autoRun, setAutoRun] = useState<boolean>(true);
  const [engineHealth, setEngineHealth] = useState<{
    ok: boolean;
    binaryPath?: string;
  } | null>(null);

  const runOptimization = useCallback(async (payload: OptimizationInput) => {
    setLoading(true);
    setError(null);
    try {
      if (window.desktopApi?.optimize) {
        const data = await window.desktopApi.optimize(payload);
        setReport(data);
        return;
      }
      const resp = await fetch('/api/optimize', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload),
      });
      const data = await resp.json();
      if (!resp.ok) {
        throw new Error(data.error || 'Optimization failed');
      }
      setReport(data as ComparisonReport);
    } catch (err) {
      setError(err instanceof Error ? err.message : 'Failed to reach C++ engine');
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    if (window.desktopApi?.health) {
      window.desktopApi
        .health()
        .then((d) => setEngineHealth(d))
        .catch(() => setEngineHealth({ ok: false }));
      return;
    }
    fetch('/api/health')
      .then((r) => r.json())
      .then((d) => setEngineHealth(d))
      .catch(() => setEngineHealth({ ok: false }));
  }, []);

  useEffect(() => {
    if (!autoRun) return;
    const timer = setTimeout(() => {
      runOptimization(input);
    }, 220);
    return () => clearTimeout(timer);
  }, [input, autoRun, runOptimization]);

  const handlePresetChange = (id: string) => {
    const found = SCENARIO_PRESETS.find((p) => p.id === id);
    if (!found) return;
    setPresetId(id);
    const cloned = structuredClone(found.input);
    setInput(cloned);
    if (!autoRun) {
      runOptimization(cloned);
    }
  };

  const selectedAlgo = useMemo(() => {
    if (!report) return null;
    return (
      report.algorithmResults.find((a) => a.algorithmId === selectedAlgoId) ||
      report.algorithmResults[0] ||
      null
    );
  }, [report, selectedAlgoId]);

  const dpBottomUp = report?.algorithmResults.find(
    (a) => a.algorithmId === 'dp_01_bottom_up'
  );
  const greedy01 = report?.algorithmResults.find(
    (a) => a.algorithmId === 'greedy_01'
  );
  const fractional = report?.algorithmResults.find(
    (a) => a.algorithmId === 'greedy_fractional'
  );

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col">
      {/* Top Header */}
      <header className="sticky top-0 z-30 border-b border-slate-800/80 bg-slate-950/90 backdrop-blur-md">
        <div className="max-w-[1600px] mx-auto px-4 sm:px-6 py-3 flex flex-wrap items-center justify-between gap-4">
          <div className="flex items-center gap-3">
            <div className="w-10 h-10 rounded-xl bg-gradient-to-br from-cyan-500 to-blue-600 flex items-center justify-center shadow-lg shadow-cyan-500/20">
              <Cpu className="w-5 h-5 text-slate-950" />
            </div>
            <div>
              <div className="flex items-center gap-2">
                <h1 className="text-base sm:text-lg font-bold tracking-tight text-slate-100">
                  BudgetOptimizer
                </h1>
                <span className="text-[11px] font-mono px-2 py-0.5 rounded-full bg-cyan-500/15 text-cyan-300 border border-cyan-500/30">
                  CSE 221
                </span>
              </div>
              <p className="text-xs text-slate-400">
                From-Scratch C++17 Algorithms · DP vs. Greedy · Binary Search · Monte Carlo · MST
              </p>
            </div>
          </div>

          <div className="flex flex-wrap items-center gap-2.5">
            {/* Engine Status Pill */}
            <div
              className={`inline-flex items-center gap-2 px-3 py-1.5 rounded-xl border text-xs ${
                engineHealth?.ok
                  ? 'bg-emerald-500/10 border-emerald-500/30 text-emerald-300'
                  : 'bg-rose-500/10 border-rose-500/30 text-rose-300'
              }`}
            >
              <span
                className={`w-2 h-2 rounded-full ${
                  engineHealth?.ok ? 'bg-emerald-400 animate-pulse' : 'bg-rose-400'
                }`}
              />
              <span>
                {engineHealth?.ok ? 'C++17 Binary Ready' : 'C++ Bridge Offline'}
              </span>
              {report?._bridgeMeta && (
                <span className="font-mono text-[11px] text-emerald-200/80">
                  ({report._bridgeMeta.bridgeRoundTripMs} ms)
                </span>
              )}
            </div>

            {/* Scenario Preset Selector */}
            <select
              value={presetId}
              onChange={(e) => handlePresetChange(e.target.value)}
              className="px-3 py-1.5 rounded-xl bg-slate-900 border border-slate-700 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
            >
              {SCENARIO_PRESETS.map((p) => (
                <option key={p.id} value={p.id}>
                  Preset: {p.title}
                </option>
              ))}
            </select>

            <label className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-xl bg-slate-900 border border-slate-800 text-xs text-slate-300 cursor-pointer">
              <input
                type="checkbox"
                checked={autoRun}
                onChange={(e) => setAutoRun(e.target.checked)}
                className="accent-cyan-500"
              />
              Live Run
            </label>

            <button
              type="button"
              onClick={() => runOptimization(input)}
              disabled={loading}
              className="inline-flex items-center gap-1.5 px-4 py-1.5 rounded-xl bg-cyan-500 hover:bg-cyan-400 disabled:opacity-60 text-slate-950 font-semibold text-xs transition cursor-pointer shadow-lg shadow-cyan-500/20"
            >
              <Play className="w-3.5 h-3.5 fill-current" />
              {loading ? 'Running C++...' : 'Run Optimizer'}
            </button>
          </div>
        </div>
      </header>

      {/* Main Content Layout */}
      <div className="max-w-[1600px] w-full mx-auto px-4 sm:px-6 py-6 flex-1 grid grid-cols-1 lg:grid-cols-12 gap-6">
        {/* Left Control Rail */}
        <aside className="lg:col-span-3 space-y-4">
          {/* Budget & Quantization */}
          <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4 space-y-4">
            <div className="flex items-center gap-2 text-xs font-semibold uppercase tracking-wider text-slate-300">
              <SlidersHorizontal className="w-4 h-4 text-cyan-400" />
              Budget & Parameters
            </div>

            <div>
              <div className="flex justify-between text-xs mb-1.5">
                <span className="text-slate-400">Total Available Budget</span>
                <span className="font-mono font-bold text-cyan-300">
                  ${input.config.totalBudget}M
                </span>
              </div>
              <input
                type="range"
                min="10"
                max="300"
                step="1"
                value={input.config.totalBudget}
                onChange={(e) =>
                  setInput({
                    ...input,
                    config: { ...input.config, totalBudget: Number(e.target.value) },
                  })
                }
                className="w-full accent-cyan-500 cursor-pointer"
              />
            </div>

            <div className="grid grid-cols-2 gap-2.5">
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  DP Step ($M)
                </label>
                <select
                  value={input.config.budgetStep}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: { ...input.config, budgetStep: Number(e.target.value) },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs font-mono"
                >
                  <option value={1}>1 (Exact)</option>
                  <option value={2}>2</option>
                  <option value={5}>5</option>
                  <option value={0}>Auto</option>
                </select>
              </div>
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  Target Benefit
                </label>
                <input
                  type="number"
                  min="1"
                  value={input.config.targetBenefitThreshold}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        targetBenefitThreshold: Number(e.target.value),
                      },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs font-mono"
                />
              </div>
            </div>

            <div className="grid grid-cols-2 gap-2.5">
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  Greedy Rank Key
                </label>
                <select
                  value={input.config.sortCriterion}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        sortCriterion: e.target.value as SortCriterion,
                      },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs"
                >
                  <option value="roi">ROI (Benefit/Cost)</option>
                  <option value="benefit">Expected Benefit</option>
                  <option value="cost">Lowest Cost</option>
                  <option value="priority">Priority</option>
                </select>
              </div>
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  Custom Sorter
                </label>
                <select
                  value={input.config.sortAlgorithm}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        sortAlgorithm: e.target.value as SortAlgorithm,
                      },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs"
                >
                  <option value="merge_sort">Merge Sort</option>
                  <option value="randomized_quicksort">Rand QuickSort</option>
                </select>
              </div>
            </div>

            <div className="space-y-2 pt-1">
              <label className="flex items-center justify-between text-xs text-slate-300 cursor-pointer">
                <span>Enforce Sector/Mutex/Dep Rules</span>
                <input
                  type="checkbox"
                  checked={input.config.enforceConstraints}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        enforceConstraints: e.target.checked,
                      },
                    })
                  }
                  className="accent-cyan-500"
                />
              </label>
              <label className="flex items-center justify-between text-xs text-slate-300 cursor-pointer">
                <span>Include Top-Down Memoization DP</span>
                <input
                  type="checkbox"
                  checked={input.config.includeTopDownDP}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: { ...input.config, includeTopDownDP: e.target.checked },
                    })
                  }
                  className="accent-cyan-500"
                />
              </label>
            </div>
          </div>

          {/* Sector Constraints */}
          <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4 space-y-3">
            <div className="flex items-center justify-between">
              <span className="text-xs font-semibold uppercase tracking-wider text-slate-300">
                Sector Caps (Min / Max $M)
              </span>
              <span className="text-[11px] text-slate-500">
                {input.config.enforceConstraints ? 'Active' : 'Bypassed'}
              </span>
            </div>
            <div className="space-y-2.5">
              {input.sectorConstraints.map((sc, idx) => (
                <div
                  key={sc.sector}
                  className="p-2.5 rounded-xl bg-slate-950/70 border border-slate-800/80 space-y-1.5"
                >
                  <div className="text-xs font-medium text-slate-200">{sc.sector}</div>
                  <div className="grid grid-cols-2 gap-2">
                    <div>
                      <span className="text-[10px] text-slate-500">Min $M</span>
                      <input
                        type="number"
                        min="0"
                        value={sc.minBudget}
                        onChange={(e) => {
                          const next = [...input.sectorConstraints];
                          next[idx] = { ...sc, minBudget: Number(e.target.value) };
                          setInput({ ...input, sectorConstraints: next });
                        }}
                        className="w-full px-2 py-1 rounded bg-slate-900 border border-slate-700 text-xs font-mono"
                      />
                    </div>
                    <div>
                      <span className="text-[10px] text-slate-500">Max $M</span>
                      <input
                        type="number"
                        min="0"
                        value={sc.maxBudget}
                        onChange={(e) => {
                          const next = [...input.sectorConstraints];
                          next[idx] = { ...sc, maxBudget: Number(e.target.value) };
                          setInput({ ...input, sectorConstraints: next });
                        }}
                        className="w-full px-2 py-1 rounded bg-slate-900 border border-slate-700 text-xs font-mono"
                      />
                    </div>
                  </div>
                </div>
              ))}
            </div>
          </div>

          {/* Infrastructure MST & Monte Carlo Controls */}
          <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4 space-y-3">
            <div className="flex items-center gap-2 text-xs font-semibold uppercase tracking-wider text-slate-300">
              <Network className="w-4 h-4 text-emerald-400" />
              Infrastructure MST & Risk
            </div>

            <label className="flex items-center justify-between text-xs text-slate-300 cursor-pointer">
              <span>Enable Infrastructure MST Mode</span>
              <input
                type="checkbox"
                checked={input.config.enableInfrastructureMST}
                onChange={(e) =>
                  setInput({
                    ...input,
                    config: {
                      ...input.config,
                      enableInfrastructureMST: e.target.checked,
                    },
                  })
                }
                className="accent-emerald-500"
              />
            </label>

            {input.config.enableInfrastructureMST && (
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  MST Algorithm (From Scratch)
                </label>
                <select
                  value={input.config.mstAlgorithm}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        mstAlgorithm: e.target.value as MstAlgorithm,
                      },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs"
                >
                  <option value="kruskal">Kruskal&apos;s (Merge Sort + Union-Find)</option>
                  <option value="prim">Prim&apos;s (Custom Binary Min-Heap)</option>
                </select>
              </div>
            )}

            <div className="grid grid-cols-2 gap-2.5 pt-1">
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  MC Trials
                </label>
                <input
                  type="number"
                  min="100"
                  max="5000"
                  step="100"
                  value={input.config.monteCarloTrials}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        monteCarloTrials: Number(e.target.value),
                      },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs font-mono"
                />
              </div>
              <div>
                <label className="block text-[11px] text-slate-400 mb-1">
                  Cost Risk (±%)
                </label>
                <input
                  type="number"
                  min="0"
                  max="60"
                  value={input.config.costVolatilityPct}
                  onChange={(e) =>
                    setInput({
                      ...input,
                      config: {
                        ...input.config,
                        costVolatilityPct: Number(e.target.value),
                      },
                    })
                  }
                  className="w-full px-2.5 py-1.5 rounded-lg bg-slate-950 border border-slate-700 text-xs font-mono"
                />
              </div>
            </div>
          </div>
        </aside>

        {/* Right Main Workspace */}
        <main className="lg:col-span-9 space-y-5">
          {/* Navigation Tabs */}
          <div className="flex flex-wrap items-center gap-2 bg-slate-900/60 border border-slate-800 p-1.5 rounded-2xl">
            {[
              { key: 'overview', label: 'Overview & Comparison', icon: BarChart3 },
              { key: 'projects', label: `Projects (${input.projects.length})`, icon: FolderKanban },
              { key: 'inspector', label: 'Algorithm Inspector & DP Table', icon: Terminal },
              { key: 'analytics', label: 'Complexity, Sensitivity & Risk', icon: Activity },
            ].map(({ key, label, icon: Icon }) => (
              <button
                key={key}
                type="button"
                onClick={() => setActiveTab(key as TabKey)}
                className={`inline-flex items-center gap-2 px-4 py-2 rounded-xl text-xs font-medium transition cursor-pointer ${
                  activeTab === key
                    ? 'bg-cyan-500 text-slate-950 font-semibold shadow-md shadow-cyan-500/20'
                    : 'text-slate-300 hover:bg-slate-800/80'
                }`}
              >
                <Icon className="w-4 h-4" />
                {label}
              </button>
            ))}
          </div>

          {error && (
            <div className="p-4 rounded-2xl bg-rose-500/15 border border-rose-500/40 text-rose-200 text-xs flex items-center gap-3">
              <AlertTriangle className="w-5 h-5 text-rose-400 shrink-0" />
              <div>
                <div className="font-semibold">C++ Engine Error</div>
                <div>{error}</div>
              </div>
            </div>
          )}

          {report && report.warnings.length > 0 && (
            <div className="p-3.5 rounded-2xl bg-amber-500/10 border border-amber-500/30 text-amber-200 text-xs space-y-1">
              {report.warnings.map((w, i) => (
                <div key={i} className="flex items-center gap-2">
                  <AlertTriangle className="w-4 h-4 text-amber-400 shrink-0" />
                  <span>{w}</span>
                </div>
              ))}
            </div>
          )}

          {activeTab === 'projects' && (
            <ProjectsPanel
              projects={input.projects}
              sectorConstraints={input.sectorConstraints}
              onChangeProjects={(projects) => setInput({ ...input, projects })}
              onChangeConstraints={(sectorConstraints) =>
                setInput({ ...input, sectorConstraints })
              }
            />
          )}

          {activeTab === 'inspector' && report && <InspectorPanel report={report} />}

          {activeTab === 'analytics' && report && (
            <AnalyticsPanel
              report={report}
              infraNodes={input.infraNodes}
              infraEdges={input.infraEdges}
            />
          )}

          {activeTab === 'overview' && report && (
            <div className="space-y-6">
              {/* KPI Summary Row */}
              <div className="grid grid-cols-1 sm:grid-cols-2 xl:grid-cols-4 gap-4">
                <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4">
                  <div className="text-[11px] uppercase tracking-wider text-slate-400">
                    0/1 DP Optimal Benefit
                  </div>
                  <div className="mt-1 flex items-baseline justify-between">
                    <span className="text-2xl font-bold font-mono text-cyan-300">
                      {dpBottomUp ? dpBottomUp.totalBenefit.toFixed(1) : '—'}
                    </span>
                    <span className="text-xs font-mono text-slate-400">
                      {dpBottomUp ? `${dpBottomUp.executionTimeUs.toFixed(1)} µs` : ''}
                    </span>
                  </div>
                  <div className="mt-1 text-[11px] text-slate-400">
                    Effective Budget: ${report.effectiveProjectBudget.toFixed(1)}M
                    {report.mstResult.enabled
                      ? ` (after $${report.mstResult.totalBaselineCost.toFixed(1)}M MST)`
                      : ''}
                  </div>
                </div>

                <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4">
                  <div className="text-[11px] uppercase tracking-wider text-slate-400">
                    Greedy 0/1 Optimality Gap
                  </div>
                  <div className="mt-1 flex items-baseline justify-between">
                    <span
                      className={`text-2xl font-bold font-mono ${
                        report.greedy01OptimalityGap > 0.01
                          ? 'text-amber-300'
                          : 'text-emerald-300'
                      }`}
                    >
                      -{report.greedy01OptimalityGap.toFixed(1)}
                    </span>
                    <span className="text-xs font-mono text-slate-400">
                      {report.greedy01OptimalityGapPct.toFixed(1)}% loss
                    </span>
                  </div>
                  <div className="mt-1 text-[11px] text-slate-400">
                    Greedy Benefit: {greedy01 ? greedy01.totalBenefit.toFixed(1) : '—'} pts
                  </div>
                </div>

                <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4">
                  <div className="text-[11px] uppercase tracking-wider text-slate-400">
                    Fractional Upper Bound
                  </div>
                  <div className="mt-1 flex items-baseline justify-between">
                    <span className="text-2xl font-bold font-mono text-emerald-300">
                      {fractional ? fractional.totalBenefit.toFixed(1) : '—'}
                    </span>
                    <span className="text-xs font-mono text-slate-400">
                      {fractional ? `${fractional.executionTimeUs.toFixed(1)} µs` : ''}
                    </span>
                  </div>
                  <div className="mt-1 text-[11px] text-slate-400">
                    Optimal when partial funding is allowed
                  </div>
                </div>

                <div className="bg-slate-900/70 border border-slate-800 rounded-2xl p-4">
                  <div className="text-[11px] uppercase tracking-wider text-slate-400">
                    MC Budget Reliability (DP)
                  </div>
                  <div className="mt-1 flex items-baseline justify-between">
                    <span className="text-2xl font-bold font-mono text-violet-300">
                      {report.monteCarloDP.withinBudgetProbabilityPct.toFixed(1)}%
                    </span>
                    <span className="text-xs font-mono text-slate-400">
                      B*=${report.binarySearchResult.minimumBudgetRequired.toFixed(0)}M
                    </span>
                  </div>
                  <div className="mt-1 text-[11px] text-slate-400">
                    Across {report.monteCarloDP.trials.toLocaleString()} simulated trials
                  </div>
                </div>
              </div>

              {/* Greedy vs DP Diagnostic Callout */}
              <div
                className={`p-4 rounded-2xl border text-xs flex items-start gap-3 ${
                  report.greedy01OptimalityGap > 0.01
                    ? 'bg-amber-500/10 border-amber-500/30 text-amber-100'
                    : 'bg-emerald-500/10 border-emerald-500/30 text-emerald-100'
                }`}
              >
                <Sparkles
                  className={`w-5 h-5 shrink-0 mt-0.5 ${
                    report.greedy01OptimalityGap > 0.01
                      ? 'text-amber-400'
                      : 'text-emerald-400'
                  }`}
                />
                <div>
                  <div className="font-semibold mb-0.5">
                    CSE 221 Insight — Greedy 0/1 vs. 0/1 Knapsack Dynamic Programming
                  </div>
                  <p className="text-slate-200/90 leading-relaxed">
                    {report.greedyFailureAnalysis}
                  </p>
                </div>
              </div>

              {/* Side-by-Side Comparison + Sector Donut */}
              <div className="grid grid-cols-1 xl:grid-cols-12 gap-6">
                <div className="xl:col-span-7 bg-slate-900/70 border border-slate-800 rounded-2xl p-5">
                  <div className="mb-4">
                    <h2 className="text-sm font-semibold text-slate-100">
                      Side-by-Side Algorithm Comparison
                    </h2>
                    <p className="text-xs text-slate-400">
                      Click any algorithm card to inspect its sector distribution and funded projects below.
                    </p>
                  </div>
                  <AlgorithmComparisonChart
                    results={report.algorithmResults}
                    selectedId={selectedAlgo?.algorithmId || 'dp_01_bottom_up'}
                    onSelect={setSelectedAlgoId}
                  />
                </div>

                <div className="xl:col-span-5 bg-slate-900/70 border border-slate-800 rounded-2xl p-5 flex flex-col justify-between">
                  <div>
                    <h2 className="text-sm font-semibold text-slate-100">
                      Budget Distribution by Sector
                    </h2>
                    <p className="text-xs text-slate-400 mb-5">
                      Showing allocation for:{' '}
                      <span className="text-cyan-300 font-medium">
                        {selectedAlgo?.algorithmName}
                      </span>
                    </p>
                  </div>
                  {selectedAlgo && (
                    <SectorDonutChart
                      allocations={selectedAlgo.allocations}
                      effectiveBudget={selectedAlgo.effectiveBudget}
                    />
                  )}
                </div>
              </div>

              {/* Selected Algorithm Allocation Table */}
              {selectedAlgo && (
                <div className="bg-slate-900/70 border border-slate-800 rounded-2xl overflow-hidden">
                  <div className="px-5 py-3.5 border-b border-slate-800 flex flex-wrap items-center justify-between gap-2">
                    <div>
                      <h3 className="text-sm font-semibold text-slate-100">
                        Funded Initiatives — {selectedAlgo.algorithmName}
                      </h3>
                      <p className="text-xs text-slate-400">
                        {selectedAlgo.allocations.length} project(s) funded · Cost $
                        {selectedAlgo.totalCostUsed.toFixed(1)}M / $
                        {selectedAlgo.effectiveBudget.toFixed(1)}M · Benefit{' '}
                        {selectedAlgo.totalBenefit.toFixed(2)} pts
                      </p>
                    </div>
                    <span className="text-xs font-mono text-slate-400">
                      Space: {selectedAlgo.spaceComplexity}
                    </span>
                  </div>

                  <div className="overflow-x-auto">
                    <table className="w-full text-left text-xs">
                      <thead className="bg-slate-950/70 text-slate-400 border-b border-slate-800">
                        <tr>
                          <th className="py-2.5 px-4">Project</th>
                          <th className="py-2.5 px-4">Sector</th>
                          <th className="py-2.5 px-4 text-right">Funding Share</th>
                          <th className="py-2.5 px-4 text-right">Allocated Cost</th>
                          <th className="py-2.5 px-4 text-right">Achieved Benefit</th>
                          <th className="py-2.5 px-4 text-right">ROI</th>
                        </tr>
                      </thead>
                      <tbody className="divide-y divide-slate-800/70">
                        {selectedAlgo.allocations.length === 0 ? (
                          <tr>
                            <td colSpan={6} className="py-6 text-center text-slate-500">
                              No projects funded under current constraints.
                            </td>
                          </tr>
                        ) : (
                          selectedAlgo.allocations.map((ap) => (
                            <tr key={ap.projectId} className="hover:bg-slate-800/40">
                              <td className="py-2.5 px-4 font-medium text-slate-100">
                                {ap.name}
                              </td>
                              <td className="py-2.5 px-4 text-slate-300">{ap.sector}</td>
                              <td className="py-2.5 px-4 text-right font-mono text-cyan-300">
                                {ap.fractionOrUnits > 1.001
                                  ? `${ap.fractionOrUnits.toFixed(0)} units`
                                  : `${(ap.fractionOrUnits * 100).toFixed(1)}%`}
                              </td>
                              <td className="py-2.5 px-4 text-right font-mono">
                                ${ap.allocatedCost.toFixed(2)}M
                              </td>
                              <td className="py-2.5 px-4 text-right font-mono text-emerald-300 font-semibold">
                                {ap.achievedBenefit.toFixed(2)}
                              </td>
                              <td className="py-2.5 px-4 text-right font-mono text-slate-300">
                                {ap.roi.toFixed(2)}x
                              </td>
                            </tr>
                          ))
                        )}
                      </tbody>
                    </table>
                  </div>
                </div>
              )}
            </div>
          )}
        </main>
      </div>
    </div>
  );
}

export default App;
