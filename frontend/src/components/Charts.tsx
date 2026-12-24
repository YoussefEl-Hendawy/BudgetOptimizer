import React, { useState } from 'react';
import {
  AlgorithmResult,
  AllocatedProject,
  BinarySearchResult,
  InfrastructureEdge,
  InfrastructureNode,
  MonteCarloResult,
  MSTResult,
  ScalingBenchmarkPoint,
} from '../types';

const SECTOR_COLORS: Record<string, string> = {
  Healthcare: '#06b6d4',
  Education: '#8b5cf6',
  Infrastructure: '#f59e0b',
  'Public Services': '#10b981',
  General: '#64748b',
};

export function getSectorColor(sector: string, idx = 0): string {
  if (SECTOR_COLORS[sector]) return SECTOR_COLORS[sector];
  const palette = ['#ec4899', '#3b82f6', '#14b8a6', '#f97316', '#a855f7'];
  return palette[idx % palette.length];
}

export const SectorDonutChart: React.FC<{
  allocations: AllocatedProject[];
  effectiveBudget: number;
}> = ({ allocations, effectiveBudget }) => {
  const [hoveredSector, setHoveredSector] = useState<string | null>(null);

  const bySector = new Map<string, number>();
  let totalUsed = 0;
  for (const a of allocations) {
    bySector.set(a.sector, (bySector.get(a.sector) || 0) + a.allocatedCost);
    totalUsed += a.allocatedCost;
  }
  const slack = Math.max(0, effectiveBudget - totalUsed);
  const entries = Array.from(bySector.entries());
  if (slack > 0.01) {
    entries.push(['Unallocated Slack', slack]);
  }

  const total = entries.reduce((acc, [, v]) => acc + v, 0) || 1;
  const radius = 64;
  const circumference = 2 * Math.PI * radius;
  let offset = 0;

  return (
    <div className="flex flex-col sm:flex-row items-center gap-6">
      <div className="relative w-44 h-44 shrink-0">
        <svg viewBox="0 0 180 180" className="w-full h-full -rotate-90">
          <circle
            cx="90"
            cy="90"
            r={radius}
            fill="none"
            stroke="#1e293b"
            strokeWidth="24"
          />
          {entries.map(([sector, value], idx) => {
            const frac = value / total;
            const dash = frac * circumference;
            const color =
              sector === 'Unallocated Slack'
                ? '#334155'
                : getSectorColor(sector, idx);
            const currentOffset = offset;
            offset += dash;
            const isHovered = hoveredSector === sector;
            return (
              <circle
                key={sector}
                cx="90"
                cy="90"
                r={radius}
                fill="none"
                stroke={color}
                strokeWidth={isHovered ? 28 : 23}
                strokeDasharray={`${dash} ${circumference - dash}`}
                strokeDashoffset={-currentOffset}
                className="transition-all duration-200 cursor-pointer"
                onMouseEnter={() => setHoveredSector(sector)}
                onMouseLeave={() => setHoveredSector(null)}
              />
            );
          })}
        </svg>
        <div className="absolute inset-0 flex flex-col items-center justify-center text-center pointer-events-none">
          <span className="text-[11px] uppercase tracking-wider text-slate-400">
            {hoveredSector || 'Used'}
          </span>
          <span className="text-lg font-bold text-slate-100">
            $
            {hoveredSector
              ? (entries.find(([s]) => s === hoveredSector)?.[1] ?? 0).toFixed(1)
              : totalUsed.toFixed(1)}
            M
          </span>
          <span className="text-[11px] text-slate-400">
            of ${effectiveBudget.toFixed(1)}M
          </span>
        </div>
      </div>

      <div className="flex-1 w-full space-y-2">
        {entries.map(([sector, value], idx) => {
          const pct = ((value / total) * 100).toFixed(1);
          const color =
            sector === 'Unallocated Slack'
              ? '#475569'
              : getSectorColor(sector, idx);
          return (
            <div
              key={sector}
              onMouseEnter={() => setHoveredSector(sector)}
              onMouseLeave={() => setHoveredSector(null)}
              className={`flex items-center justify-between px-2.5 py-1.5 rounded-lg border transition ${
                hoveredSector === sector
                  ? 'bg-slate-800/90 border-slate-600'
                  : 'bg-slate-900/50 border-slate-800/70'
              }`}
            >
              <div className="flex items-center gap-2 min-w-0">
                <span
                  className="w-2.5 h-2.5 rounded-full shrink-0"
                  style={{ backgroundColor: color }}
                />
                <span className="text-xs font-medium text-slate-200 truncate">
                  {sector}
                </span>
              </div>
              <div className="text-xs font-mono text-slate-300 shrink-0 ml-2">
                ${value.toFixed(1)}M{' '}
                <span className="text-slate-500">({pct}%)</span>
              </div>
            </div>
          );
        })}
      </div>
    </div>
  );
};

export const AlgorithmComparisonChart: React.FC<{
  results: AlgorithmResult[];
  selectedId: string;
  onSelect: (id: string) => void;
}> = ({ results, selectedId, onSelect }) => {
  const maxBenefit = Math.max(...results.map((r) => r.totalBenefit), 1);

  return (
    <div className="space-y-3">
      {results.map((r) => {
        const pct = (r.totalBenefit / maxBenefit) * 100;
        const isGreedyFail =
          r.algorithmId === 'greedy_01' &&
          results.some(
            (d) =>
              d.algorithmId === 'dp_01_bottom_up' &&
              d.totalBenefit > r.totalBenefit + 1e-6
          );
        const barColor = !r.feasible
          ? 'bg-rose-500/60'
          : isGreedyFail
          ? 'bg-amber-500'
          : r.algorithmId.startsWith('dp_01')
          ? 'bg-cyan-500'
          : r.algorithmId === 'dp_bounded_constrained'
          ? 'bg-violet-500'
          : 'bg-emerald-500';

        const isSelected = r.algorithmId === selectedId;
        return (
          <button
            key={r.algorithmId}
            type="button"
            onClick={() => onSelect(r.algorithmId)}
            className={`w-full text-left p-3 rounded-xl border transition ${
              isSelected
                ? 'bg-slate-800/80 border-cyan-500/60 shadow-lg shadow-cyan-950/30'
                : 'bg-slate-900/50 border-slate-800 hover:border-slate-700'
            }`}
          >
            <div className="flex flex-wrap items-center justify-between gap-2 mb-1.5">
              <div className="flex items-center gap-2">
                <span className="text-sm font-semibold text-slate-100">
                  {r.algorithmName}
                </span>
                <span className="text-[11px] font-mono px-2 py-0.5 rounded-full bg-slate-800 text-slate-300 border border-slate-700">
                  {r.timeComplexity}
                </span>
                {!r.feasible && (
                  <span className="text-[11px] px-2 py-0.5 rounded-full bg-rose-500/20 text-rose-300 border border-rose-500/30">
                    Infeasible
                  </span>
                )}
                {isGreedyFail && (
                  <span className="text-[11px] px-2 py-0.5 rounded-full bg-amber-500/20 text-amber-300 border border-amber-500/30">
                    Suboptimal Greedy
                  </span>
                )}
              </div>
              <div className="flex items-center gap-4 text-xs font-mono">
                <span className="text-slate-400">
                  {r.executionTimeUs.toFixed(1)} µs · {r.operationsCount.toLocaleString()} ops
                </span>
                <span className="text-sm font-bold text-slate-100">
                  {r.totalBenefit.toFixed(2)} pts
                </span>
              </div>
            </div>
            <div className="w-full h-2.5 bg-slate-950 rounded-full overflow-hidden border border-slate-800">
              <div
                className={`h-full rounded-full transition-all duration-500 ${barColor}`}
                style={{ width: `${Math.max(2, pct)}%` }}
              />
            </div>
            <div className="flex items-center justify-between mt-1.5 text-[11px] text-slate-400">
              <span>{r.feasibilityNote}</span>
              <span className="font-mono shrink-0 ml-2">
                Cost: ${r.totalCostUsed.toFixed(1)}M ({r.budgetUtilizationPct.toFixed(1)}%)
              </span>
            </div>
          </button>
        );
      })}
    </div>
  );
};

export const ScalingComplexityChart: React.FC<{
  points: ScalingBenchmarkPoint[];
}> = ({ points }) => {
  const [metric, setMetric] = useState<'ops' | 'time'>('ops');
  if (points.length === 0) return null;

  const w = 520;
  const h = 230;
  const pad = { top: 20, right: 20, bottom: 38, left: 58 };
  const plotW = w - pad.left - pad.right;
  const plotH = h - pad.top - pad.bottom;

  const maxY = Math.max(
    ...points.map((p) =>
      metric === 'ops'
        ? Math.max(p.dpOps, p.greedyOps)
        : Math.max(p.dpTimeUs, p.greedyTimeUs)
    ),
    1
  );

  const xFor = (i: number) =>
    pad.left + (i / Math.max(1, points.length - 1)) * plotW;
  const yFor = (val: number) => pad.top + plotH - (val / maxY) * plotH;

  const dpPath = points
    .map((p, i) => {
      const v = metric === 'ops' ? p.dpOps : p.dpTimeUs;
      return `${i === 0 ? 'M' : 'L'} ${xFor(i)} ${yFor(v)}`;
    })
    .join(' ');

  const greedyPath = points
    .map((p, i) => {
      const v = metric === 'ops' ? p.greedyOps : p.greedyTimeUs;
      return `${i === 0 ? 'M' : 'L'} ${xFor(i)} ${yFor(v)}`;
    })
    .join(' ');

  return (
    <div>
      <div className="flex items-center justify-between mb-3">
        <div className="flex items-center gap-4 text-xs">
          <span className="flex items-center gap-1.5 text-cyan-300">
            <span className="w-3 h-0.5 bg-cyan-400 inline-block" /> 0/1 DP O(n·B)
          </span>
          <span className="flex items-center gap-1.5 text-emerald-300">
            <span className="w-3 h-0.5 bg-emerald-400 inline-block" /> Greedy O(n log n)
          </span>
        </div>
        <div className="inline-flex rounded-lg bg-slate-950 p-0.5 border border-slate-800 text-xs">
          <button
            type="button"
            onClick={() => setMetric('ops')}
            className={`px-2.5 py-1 rounded-md transition ${
              metric === 'ops'
                ? 'bg-slate-800 text-cyan-300 font-medium'
                : 'text-slate-400 hover:text-slate-200'
            }`}
          >
            Operations
          </button>
          <button
            type="button"
            onClick={() => setMetric('time')}
            className={`px-2.5 py-1 rounded-md transition ${
              metric === 'time'
                ? 'bg-slate-800 text-cyan-300 font-medium'
                : 'text-slate-400 hover:text-slate-200'
            }`}
          >
            Time (µs)
          </button>
        </div>
      </div>

      <svg viewBox={`0 0 ${w} ${h}`} className="w-full h-auto overflow-visible">
        {[0, 0.25, 0.5, 0.75, 1].map((t) => {
          const y = pad.top + plotH * (1 - t);
          return (
            <g key={t}>
              <line
                x1={pad.left}
                y1={y}
                x2={w - pad.right}
                y2={y}
                stroke="#1e293b"
                strokeDasharray="3 3"
              />
              <text
                x={pad.left - 8}
                y={y + 4}
                textAnchor="end"
                className="fill-slate-400 text-[10px] font-mono"
              >
                {Math.round(maxY * t).toLocaleString()}
              </text>
            </g>
          );
        })}

        <path d={dpPath} fill="none" stroke="#22d3ee" strokeWidth="2.5" />
        <path d={greedyPath} fill="none" stroke="#34d399" strokeWidth="2.5" />

        {points.map((p, i) => {
          const dpV = metric === 'ops' ? p.dpOps : p.dpTimeUs;
          const grV = metric === 'ops' ? p.greedyOps : p.greedyTimeUs;
          return (
            <g key={p.numProjects}>
              <circle cx={xFor(i)} cy={yFor(dpV)} r="4" fill="#22d3ee" />
              <circle cx={xFor(i)} cy={yFor(grV)} r="4" fill="#34d399" />
              <text
                x={xFor(i)}
                y={h - 14}
                textAnchor="middle"
                className="fill-slate-400 text-[10px] font-mono"
              >
                n={p.numProjects} (B={p.dpCapacityUnits})
              </text>
            </g>
          );
        })}
      </svg>
    </div>
  );
};

export const SensitivityLineChart: React.FC<{
  bs: BinarySearchResult;
}> = ({ bs }) => {
  const pts = bs.sensitivityCurve;
  if (pts.length === 0) return null;

  const w = 520;
  const h = 230;
  const pad = { top: 20, right: 20, bottom: 38, left: 52 };
  const plotW = w - pad.left - pad.right;
  const plotH = h - pad.top - pad.bottom;

  const maxB = Math.max(...pts.map((p) => p.budget), 1);
  const maxY = Math.max(
    ...pts.map((p) => Math.max(p.fractionalBenefit, p.dpBenefit, p.greedy01Benefit)),
    bs.targetBenefit,
    1
  );

  const xFor = (b: number) => pad.left + (b / maxB) * plotW;
  const yFor = (val: number) => pad.top + plotH - (val / maxY) * plotH;

  const makePath = (getter: (p: typeof pts[number]) => number) =>
    pts
      .map((p, i) => `${i === 0 ? 'M' : 'L'} ${xFor(p.budget)} ${yFor(getter(p))}`)
      .join(' ');

  return (
    <div>
      <div className="flex flex-wrap items-center gap-4 text-xs mb-3">
        <span className="flex items-center gap-1.5 text-emerald-300">
          <span className="w-3 h-0.5 bg-emerald-400 inline-block" /> Fractional Upper Bound
        </span>
        <span className="flex items-center gap-1.5 text-cyan-300">
          <span className="w-3 h-0.5 bg-cyan-400 inline-block" /> 0/1 DP Optimal
        </span>
        <span className="flex items-center gap-1.5 text-amber-300">
          <span className="w-3 h-0.5 bg-amber-400 inline-block" /> Greedy 0/1
        </span>
        <span className="flex items-center gap-1.5 text-rose-300">
          <span className="w-3 h-0.5 border-t border-dashed border-rose-400 inline-block" /> Target ({bs.targetBenefit.toFixed(0)})
        </span>
      </div>

      <svg viewBox={`0 0 ${w} ${h}`} className="w-full h-auto overflow-visible">
        {[0, 0.25, 0.5, 0.75, 1].map((t) => {
          const y = pad.top + plotH * (1 - t);
          return (
            <g key={t}>
              <line
                x1={pad.left}
                y1={y}
                x2={w - pad.right}
                y2={y}
                stroke="#1e293b"
                strokeDasharray="3 3"
              />
              <text
                x={pad.left - 8}
                y={y + 4}
                textAnchor="end"
                className="fill-slate-400 text-[10px] font-mono"
              >
                {Math.round(maxY * t)}
              </text>
            </g>
          );
        })}

        {/* Target benefit horizontal dashed line */}
        <line
          x1={pad.left}
          y1={yFor(bs.targetBenefit)}
          x2={w - pad.right}
          y2={yFor(bs.targetBenefit)}
          stroke="#fb7185"
          strokeDasharray="5 4"
          strokeWidth="1.5"
        />

        {/* Binary Search B* vertical marker */}
        {bs.achievable && (
          <g>
            <line
              x1={xFor(bs.minimumBudgetRequired)}
              y1={pad.top}
              x2={xFor(bs.minimumBudgetRequired)}
              y2={pad.top + plotH}
              stroke="#38bdf8"
              strokeDasharray="4 3"
              strokeWidth="1.5"
            />
            <circle
              cx={xFor(bs.minimumBudgetRequired)}
              cy={yFor(bs.achievedBenefitAtMinBudget)}
              r="5"
              fill="#38bdf8"
              stroke="#0f172a"
              strokeWidth="2"
            />
            <text
              x={xFor(bs.minimumBudgetRequired) + 6}
              y={pad.top + 12}
              className="fill-sky-300 text-[10px] font-mono font-semibold"
            >
              B*=${bs.minimumBudgetRequired.toFixed(1)}M
            </text>
          </g>
        )}

        <path
          d={makePath((p) => p.fractionalBenefit)}
          fill="none"
          stroke="#34d399"
          strokeWidth="2"
        />
        <path
          d={makePath((p) => p.dpBenefit)}
          fill="none"
          stroke="#22d3ee"
          strokeWidth="2.5"
        />
        <path
          d={makePath((p) => p.greedy01Benefit)}
          fill="none"
          stroke="#f59e0b"
          strokeWidth="2"
        />

        {pts.map((p, idx) => (
          <g key={idx}>
            {idx % 2 === 0 || idx === pts.length - 1 ? (
              <text
                x={xFor(p.budget)}
                y={h - 14}
                textAnchor="middle"
                className="fill-slate-400 text-[10px] font-mono"
              >
                ${p.budget.toFixed(0)}M
              </text>
            ) : null}
          </g>
        ))}
      </svg>
    </div>
  );
};

export const MonteCarloHistogram: React.FC<{
  mc: MonteCarloResult;
  accentColor?: string;
}> = ({ mc, accentColor = '#22d3ee' }) => {
  if (mc.histogramCounts.length === 0) {
    return (
      <p className="text-xs text-slate-400">
        No projects allocated to simulate.
      </p>
    );
  }
  const maxC = Math.max(...mc.histogramCounts, 1);

  return (
    <div className="space-y-3">
      <div className="flex items-end gap-1.5 h-32 pt-2">
        {mc.histogramCounts.map((count, idx) => {
          const heightPct = (count / maxC) * 100;
          const lo = mc.histogramBinEdges[idx]?.toFixed(1) ?? '';
          const hi = mc.histogramBinEdges[idx + 1]?.toFixed(1) ?? '';
          return (
            <div
              key={idx}
              className="flex-1 flex flex-col items-center justify-end h-full group relative"
            >
              <div
                className="w-full rounded-t-md transition-all duration-300 opacity-85 group-hover:opacity-100"
                style={{
                  height: `${Math.max(4, heightPct)}%`,
                  backgroundColor: accentColor,
                }}
                title={`Benefit [${lo} - ${hi}]: ${count} trials`}
              />
            </div>
          );
        })}
      </div>
      <div className="flex justify-between text-[11px] font-mono text-slate-400">
        <span>P5: {mc.p5Benefit.toFixed(1)}</span>
        <span className="text-slate-200 font-semibold">
          P50: {mc.p50Benefit.toFixed(1)}
        </span>
        <span>P95: {mc.p95Benefit.toFixed(1)}</span>
      </div>
    </div>
  );
};

export const InfrastructureMSTGraph: React.FC<{
  nodes: InfrastructureNode[];
  allEdges: InfrastructureEdge[];
  mstResult: MSTResult;
}> = ({ nodes, allEdges, mstResult }) => {
  if (nodes.length === 0) {
    return (
      <p className="text-xs text-slate-400">
        No infrastructure hubs defined for this scenario.
      </p>
    );
  }

  const w = 440;
  const h = 250;
  const cx = w / 2;
  const cy = h / 2;
  const r = 86;

  const posMap = new Map<number, { x: number; y: number }>();
  nodes.forEach((node, idx) => {
    const angle = (idx / nodes.length) * 2 * Math.PI - Math.PI / 2;
    posMap.set(node.id, {
      x: cx + r * Math.cos(angle),
      y: cy + r * Math.sin(angle),
    });
  });

  const isMstEdge = (e: InfrastructureEdge) =>
    mstResult.edges.some(
      (me) =>
        (me.fromId === e.fromId && me.toId === e.toId) ||
        (me.fromId === e.toId && me.toId === e.fromId)
    );

  return (
    <svg viewBox={`0 0 ${w} ${h}`} className="w-full h-auto">
      {allEdges.map((e, idx) => {
        const p1 = posMap.get(e.fromId);
        const p2 = posMap.get(e.toId);
        if (!p1 || !p2) return null;
        const active = mstResult.enabled && isMstEdge(e);
        const mx = (p1.x + p2.x) / 2;
        const my = (p1.y + p2.y) / 2;
        return (
          <g key={idx}>
            <line
              x1={p1.x}
              y1={p1.y}
              x2={p2.x}
              y2={p2.y}
              stroke={active ? '#22d3ee' : '#334155'}
              strokeWidth={active ? 3 : 1.5}
              strokeDasharray={active ? undefined : '4 4'}
            />
            <rect
              x={mx - 16}
              y={my - 9}
              width="32"
              height="18"
              rx="4"
              fill={active ? '#0e7490' : '#0f172a'}
              stroke={active ? '#22d3ee' : '#334155'}
            />
            <text
              x={mx}
              y={my + 3}
              textAnchor="middle"
              className={`text-[10px] font-mono ${
                active ? 'fill-white font-bold' : 'fill-slate-400'
              }`}
            >
              ${e.cost}M
            </text>
          </g>
        );
      })}

      {nodes.map((node) => {
        const pos = posMap.get(node.id);
        if (!pos) return null;
        return (
          <g key={node.id}>
            <circle
              cx={pos.x}
              cy={pos.y}
              r="18"
              fill="#0f172a"
              stroke="#38bdf8"
              strokeWidth="2"
            />
            <text
              x={pos.x}
              y={pos.y + 4}
              textAnchor="middle"
              className="fill-cyan-200 text-[11px] font-mono font-bold"
            >
              H{node.id}
            </text>
            <text
              x={pos.x}
              y={pos.y + 30}
              textAnchor="middle"
              className="fill-slate-300 text-[10px] font-medium"
            >
              {node.name}
            </text>
          </g>
        );
      })}
    </svg>
  );
};
