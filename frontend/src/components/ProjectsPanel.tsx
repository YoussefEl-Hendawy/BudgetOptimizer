import React, { useState } from 'react';
import { Edit3, Plus, Trash2, Check, X } from 'lucide-react';
import { Project, SectorConstraint } from '../types';
import { getSectorColor } from './Charts';

interface ProjectsPanelProps {
  projects: Project[];
  sectorConstraints: SectorConstraint[];
  onChangeProjects: (projects: Project[]) => void;
  onChangeConstraints: (constraints: SectorConstraint[]) => void;
}

const SECTORS = ['Healthcare', 'Education', 'Infrastructure', 'Public Services', 'Energy', 'Defense'];
const TIMEFRAMES = ['Immediate', 'Short-Term', 'Medium-Term', 'Long-Term'];

export const ProjectsPanel: React.FC<ProjectsPanelProps> = ({
  projects,
  sectorConstraints,
  onChangeProjects,
  onChangeConstraints,
}) => {
  const [editingId, setEditingId] = useState<number | null>(null);
  const [draft, setDraft] = useState<Project>({
    id: 0,
    name: '',
    sector: 'Healthcare',
    cost: 15,
    expectedBenefit: 30,
    divisible: false,
    priority: 4,
    timeframe: 'Medium-Term',
    maxUnits: 1,
    dependsOnId: -1,
    mutexGroup: '',
  });

  const [newProj, setNewProj] = useState<Omit<Project, 'id'>>({
    name: '',
    sector: 'Healthcare',
    cost: 15,
    expectedBenefit: 28,
    divisible: false,
    priority: 4,
    timeframe: 'Medium-Term',
    maxUnits: 1,
    dependsOnId: -1,
    mutexGroup: '',
  });

  const handleAdd = (e: React.FormEvent) => {
    e.preventDefault();
    if (!newProj.name.trim()) return;
    const nextId = projects.reduce((m, p) => Math.max(m, p.id), 0) + 1;
    const created: Project = { ...newProj, id: nextId, name: newProj.name.trim() };
    onChangeProjects([...projects, created]);

    // Ensure sector constraint exists if new sector introduced
    if (!sectorConstraints.some((c) => c.sector === created.sector)) {
      onChangeConstraints([
        ...sectorConstraints,
        { sector: created.sector, minBudget: 0, maxBudget: 500 },
      ]);
    }
    setNewProj({ ...newProj, name: '' });
  };

  const handleDelete = (id: number) => {
    onChangeProjects(
      projects
        .filter((p) => p.id !== id)
        .map((p) => (p.dependsOnId === id ? { ...p, dependsOnId: -1 } : p))
    );
  };

  const startEdit = (p: Project) => {
    setEditingId(p.id);
    setDraft({ ...p });
  };

  const saveEdit = () => {
    onChangeProjects(projects.map((p) => (p.id === draft.id ? draft : p)));
    setEditingId(null);
  };

  return (
    <div className="space-y-6">
      {/* Add Project Form */}
      <form
        onSubmit={handleAdd}
        className="bg-slate-900/70 border border-slate-800 rounded-2xl p-5"
      >
        <div className="flex items-center justify-between mb-4">
          <div>
            <h3 className="text-sm font-semibold text-slate-100">
              Add New Candidate Initiative
            </h3>
            <p className="text-xs text-slate-400">
              Configure indivisibility (0/1 vs fractional), multi-unit scaling, dependencies, and mutex groups.
            </p>
          </div>
          <button
            type="submit"
            className="inline-flex items-center gap-1.5 px-3.5 py-2 rounded-xl bg-cyan-500 hover:bg-cyan-400 text-slate-950 font-semibold text-xs transition cursor-pointer"
          >
            <Plus className="w-4 h-4" /> Add Project
          </button>
        </div>

        <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-5 gap-3">
          <div className="lg:col-span-2">
            <label className="block text-[11px] text-slate-400 mb-1">Project Name</label>
            <input
              type="text"
              required
              placeholder="e.g., Pediatric ER Expansion"
              value={newProj.name}
              onChange={(e) => setNewProj({ ...newProj, name: e.target.value })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
            />
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Sector</label>
            <select
              value={newProj.sector}
              onChange={(e) => setNewProj({ ...newProj, sector: e.target.value })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
            >
              {SECTORS.map((s) => (
                <option key={s} value={s}>
                  {s}
                </option>
              ))}
            </select>
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Cost ($M)</label>
            <input
              type="number"
              min="1"
              step="0.5"
              value={newProj.cost}
              onChange={(e) => setNewProj({ ...newProj, cost: Number(e.target.value) })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 font-mono focus:outline-none focus:border-cyan-500"
            />
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Expected Benefit</label>
            <input
              type="number"
              min="1"
              step="0.5"
              value={newProj.expectedBenefit}
              onChange={(e) =>
                setNewProj({ ...newProj, expectedBenefit: Number(e.target.value) })
              }
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 font-mono focus:outline-none focus:border-cyan-500"
            />
          </div>
        </div>

        <div className="grid grid-cols-2 sm:grid-cols-5 gap-3 mt-3">
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Divisibility</label>
            <select
              value={newProj.divisible ? 'fractional' : '01'}
              onChange={(e) =>
                setNewProj({ ...newProj, divisible: e.target.value === 'fractional' })
              }
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 focus:outline-none focus:border-cyan-500"
            >
              <option value="01">Strictly 0/1 (Indivisible)</option>
              <option value="fractional">Fractional Allowed</option>
            </select>
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Priority (1-5)</label>
            <input
              type="number"
              min="1"
              max="5"
              value={newProj.priority}
              onChange={(e) => setNewProj({ ...newProj, priority: Number(e.target.value) })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 font-mono"
            />
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Timeframe</label>
            <select
              value={newProj.timeframe}
              onChange={(e) => setNewProj({ ...newProj, timeframe: e.target.value })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100"
            >
              {TIMEFRAMES.map((tf) => (
                <option key={tf} value={tf}>
                  {tf}
                </option>
              ))}
            </select>
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Max Units (Bounded)</label>
            <input
              type="number"
              min="1"
              max="10"
              value={newProj.maxUnits}
              onChange={(e) => setNewProj({ ...newProj, maxUnits: Number(e.target.value) })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100 font-mono"
            />
          </div>
          <div>
            <label className="block text-[11px] text-slate-400 mb-1">Mutex Group (opt.)</label>
            <input
              type="text"
              placeholder="e.g., hosp"
              value={newProj.mutexGroup}
              onChange={(e) => setNewProj({ ...newProj, mutexGroup: e.target.value })}
              className="w-full px-3 py-2 rounded-lg bg-slate-950 border border-slate-700 text-xs text-slate-100"
            />
          </div>
        </div>
      </form>

      {/* Project Table */}
      <div className="bg-slate-900/70 border border-slate-800 rounded-2xl overflow-hidden">
        <div className="px-5 py-3.5 border-b border-slate-800 flex items-center justify-between">
          <h3 className="text-sm font-semibold text-slate-100">
            Candidate Projects Portfolio ({projects.length})
          </h3>
          <span className="text-xs text-slate-400">
            Total Requested Cost: $
            {projects.reduce((s, p) => s + p.cost, 0).toFixed(1)}M
          </span>
        </div>

        <div className="overflow-x-auto">
          <table className="w-full text-left text-xs">
            <thead className="bg-slate-950/70 text-slate-400 border-b border-slate-800">
              <tr>
                <th className="py-3 px-4">ID</th>
                <th className="py-3 px-4">Name</th>
                <th className="py-3 px-4">Sector</th>
                <th className="py-3 px-4 text-right">Cost</th>
                <th className="py-3 px-4 text-right">Benefit</th>
                <th className="py-3 px-4 text-right">ROI</th>
                <th className="py-3 px-4">Type</th>
                <th className="py-3 px-4">Constraints</th>
                <th className="py-3 px-4 text-right">Actions</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-slate-800/70">
              {projects.map((p, idx) => {
                const isEdit = editingId === p.id;
                const roi = p.cost > 0 ? p.expectedBenefit / p.cost : 0;
                return (
                  <tr key={p.id} className="hover:bg-slate-800/40 transition">
                    <td className="py-3 px-4 font-mono text-slate-400">#{p.id}</td>
                    <td className="py-3 px-4 font-medium text-slate-100">
                      {isEdit ? (
                        <input
                          value={draft.name}
                          onChange={(e) => setDraft({ ...draft, name: e.target.value })}
                          className="px-2 py-1 rounded bg-slate-950 border border-cyan-500 text-xs w-44"
                        />
                      ) : (
                        <div>
                          <div>{p.name}</div>
                          <div className="text-[11px] text-slate-500">
                            P{p.priority} · {p.timeframe}
                          </div>
                        </div>
                      )}
                    </td>
                    <td className="py-3 px-4">
                      {isEdit ? (
                        <select
                          value={draft.sector}
                          onChange={(e) => setDraft({ ...draft, sector: e.target.value })}
                          className="px-2 py-1 rounded bg-slate-950 border border-slate-700 text-xs"
                        >
                          {SECTORS.map((s) => (
                            <option key={s} value={s}>{s}</option>
                          ))}
                        </select>
                      ) : (
                        <span className="inline-flex items-center gap-1.5 px-2 py-0.5 rounded-full bg-slate-950 border border-slate-800 text-[11px]">
                          <span
                            className="w-2 h-2 rounded-full"
                            style={{ backgroundColor: getSectorColor(p.sector, idx) }}
                          />
                          {p.sector}
                        </span>
                      )}
                    </td>
                    <td className="py-3 px-4 text-right font-mono">
                      {isEdit ? (
                        <input
                          type="number"
                          value={draft.cost}
                          onChange={(e) => setDraft({ ...draft, cost: Number(e.target.value) })}
                          className="w-16 px-2 py-1 rounded bg-slate-950 border border-slate-700 text-right"
                        />
                      ) : (
                        `$${p.cost.toFixed(1)}M`
                      )}
                    </td>
                    <td className="py-3 px-4 text-right font-mono text-cyan-300">
                      {isEdit ? (
                        <input
                          type="number"
                          value={draft.expectedBenefit}
                          onChange={(e) =>
                            setDraft({ ...draft, expectedBenefit: Number(e.target.value) })
                          }
                          className="w-16 px-2 py-1 rounded bg-slate-950 border border-slate-700 text-right"
                        />
                      ) : (
                        p.expectedBenefit.toFixed(1)
                      )}
                    </td>
                    <td className="py-3 px-4 text-right font-mono text-emerald-300">
                      {roi.toFixed(2)}x
                    </td>
                    <td className="py-3 px-4">
                      {isEdit ? (
                        <select
                          value={draft.divisible ? 'frac' : '01'}
                          onChange={(e) =>
                            setDraft({ ...draft, divisible: e.target.value === 'frac' })
                          }
                          className="px-2 py-1 rounded bg-slate-950 border border-slate-700 text-xs"
                        >
                          <option value="01">0/1</option>
                          <option value="frac">Fractional</option>
                        </select>
                      ) : (
                        <span
                          className={`px-2 py-0.5 rounded text-[11px] font-mono ${
                            p.divisible
                              ? 'bg-emerald-500/15 text-emerald-300 border border-emerald-500/30'
                              : 'bg-slate-800 text-slate-300 border border-slate-700'
                          }`}
                        >
                          {p.divisible ? 'Fractional' : '0/1'}
                        </span>
                      )}
                    </td>
                    <td className="py-3 px-4 text-[11px] text-slate-400">
                      <div className="flex flex-wrap gap-1">
                        {p.maxUnits > 1 && (
                          <span className="px-1.5 py-0.5 rounded bg-violet-500/15 text-violet-300 border border-violet-500/30">
                            Max {p.maxUnits}x
                          </span>
                        )}
                        {p.dependsOnId > 0 && (
                          <span className="px-1.5 py-0.5 rounded bg-amber-500/15 text-amber-300 border border-amber-500/30">
                            Req #{p.dependsOnId}
                          </span>
                        )}
                        {p.mutexGroup && (
                          <span className="px-1.5 py-0.5 rounded bg-rose-500/15 text-rose-300 border border-rose-500/30">
                            Mutex:{p.mutexGroup}
                          </span>
                        )}
                        {p.maxUnits <= 1 && p.dependsOnId <= 0 && !p.mutexGroup && (
                          <span className="text-slate-600">—</span>
                        )}
                      </div>
                    </td>
                    <td className="py-3 px-4 text-right">
                      <div className="inline-flex items-center gap-1">
                        {isEdit ? (
                          <>
                            <button
                              type="button"
                              onClick={saveEdit}
                              className="p-1.5 rounded-lg bg-emerald-500/20 text-emerald-300 hover:bg-emerald-500/30"
                              title="Save"
                            >
                              <Check className="w-3.5 h-3.5" />
                            </button>
                            <button
                              type="button"
                              onClick={() => setEditingId(null)}
                              className="p-1.5 rounded-lg bg-slate-800 text-slate-300 hover:bg-slate-700"
                              title="Cancel"
                            >
                              <X className="w-3.5 h-3.5" />
                            </button>
                          </>
                        ) : (
                          <>
                            <button
                              type="button"
                              onClick={() => startEdit(p)}
                              className="p-1.5 rounded-lg text-slate-400 hover:text-cyan-300 hover:bg-slate-800"
                              title="Edit"
                            >
                              <Edit3 className="w-3.5 h-3.5" />
                            </button>
                            <button
                              type="button"
                              onClick={() => handleDelete(p.id)}
                              className="p-1.5 rounded-lg text-slate-400 hover:text-rose-400 hover:bg-slate-800"
                              title="Delete"
                            >
                              <Trash2 className="w-3.5 h-3.5" />
                            </button>
                          </>
                        )}
                      </div>
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </table>
        </div>
      </div>
    </div>
  );
};
