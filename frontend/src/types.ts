export type SortCriterion = 'roi' | 'benefit' | 'cost' | 'priority';
export type SortAlgorithm = 'merge_sort' | 'randomized_quicksort';
export type MstAlgorithm = 'kruskal' | 'prim';

export interface Project {
  id: number;
  name: string;
  sector: string;
  cost: number;
  expectedBenefit: number;
  divisible: boolean;
  priority: number;
  timeframe: string;
  maxUnits: number;
  dependsOnId: number;
  mutexGroup: string;
}

export interface SectorConstraint {
  sector: string;
  minBudget: number;
  maxBudget: number;
}

export interface InfrastructureNode {
  id: number;
  name: string;
  sector: string;
}

export interface InfrastructureEdge {
  fromId: number;
  toId: number;
  cost: number;
  label: string;
}

export interface OptimizationConfig {
  totalBudget: number;
  budgetStep: number;
  sortCriterion: SortCriterion;
  sortAlgorithm: SortAlgorithm;
  includeTopDownDP: boolean;
  enforceConstraints: boolean;
  enableInfrastructureMST: boolean;
  mstAlgorithm: MstAlgorithm;
  targetBenefitThreshold: number;
  sensitivityPoints: number;
  monteCarloTrials: number;
  costVolatilityPct: number;
  benefitVolatilityPct: number;
  randomSeed: number;
}

export interface OptimizationInput {
  config: OptimizationConfig;
  projects: Project[];
  sectorConstraints: SectorConstraint[];
  infraNodes: InfrastructureNode[];
  infraEdges: InfrastructureEdge[];
}

export interface AllocatedProject {
  projectId: number;
  name: string;
  sector: string;
  unitCost: number;
  unitBenefit: number;
  fractionOrUnits: number;
  allocatedCost: number;
  achievedBenefit: number;
  roi: number;
  divisible: boolean;
}

export interface StepTrace {
  stepIndex: number;
  action: string;
  detail: string;
  budgetRemaining: number;
  cumulativeBenefit: number;
}

export interface DPTableSnapshot {
  fullRows: number;
  fullCols: number;
  unitStep: number;
  rowLabels: string[];
  colBudgets: number[];
  values: number[][];
}

export interface AlgorithmResult {
  algorithmId: string;
  algorithmName: string;
  category: string;
  timeComplexity: string;
  spaceComplexity: string;
  feasible: boolean;
  feasibilityNote: string;
  effectiveBudget: number;
  totalCostUsed: number;
  totalBenefit: number;
  budgetUtilizationPct: number;
  executionTimeUs: number;
  operationsCount: number;
  allocations: AllocatedProject[];
  steps: StepTrace[];
  dpTable: DPTableSnapshot;
}

export interface SortingBenchmark {
  criterion: string;
  mergeSortComplexity: string;
  mergeSortTimeUs: number;
  mergeSortComparisons: number;
  mergeSortWrites: number;
  quickSortComplexity: string;
  quickSortTimeUs: number;
  quickSortComparisons: number;
  quickSortSwaps: number;
  rankedProjectIds: number[];
  trace: StepTrace[];
}

export interface SensitivityPoint {
  budget: number;
  dpBenefit: number;
  fractionalBenefit: number;
  greedy01Benefit: number;
}

export interface BinarySearchResult {
  targetBenefit: number;
  achievable: boolean;
  minimumBudgetRequired: number;
  achievedBenefitAtMinBudget: number;
  iterations: number;
  executionTimeUs: number;
  operationsCount: number;
  searchSteps: StepTrace[];
  sensitivityCurve: SensitivityPoint[];
}

export interface MonteCarloResult {
  targetAlgorithmId: string;
  trials: number;
  nominalCost: number;
  nominalBenefit: number;
  budgetLimit: number;
  withinBudgetProbabilityPct: number;
  meanSimulatedCost: number;
  meanSimulatedBenefit: number;
  p5Benefit: number;
  p50Benefit: number;
  p95Benefit: number;
  maxObservedCost: number;
  expectedCostOverrunPct: number;
  executionTimeUs: number;
  operationsCount: number;
  histogramBinEdges: number[];
  histogramCounts: number[];
}

export interface MSTResult {
  enabled: boolean;
  connected: boolean;
  algorithmUsed: string;
  totalBaselineCost: number;
  remainingBudgetForProjects: number;
  executionTimeUs: number;
  operationsCount: number;
  edges: InfrastructureEdge[];
  steps: StepTrace[];
}

export interface ScalingBenchmarkPoint {
  numProjects: number;
  dpCapacityUnits: number;
  dpTimeUs: number;
  dpOps: number;
  greedyTimeUs: number;
  greedyOps: number;
}

export interface ComparisonReport {
  requestedBudget: number;
  effectiveProjectBudget: number;
  dpUnitStep: number;
  greedy01OptimalityGap: number;
  greedy01OptimalityGapPct: number;
  greedyFailureAnalysis: string;
  warnings: string[];
  mstResult: MSTResult;
  sortingBenchmark: SortingBenchmark;
  algorithmResults: AlgorithmResult[];
  binarySearchResult: BinarySearchResult;
  monteCarloDP: MonteCarloResult;
  monteCarloGreedy: MonteCarloResult;
  scalingBenchmark: ScalingBenchmarkPoint[];
  _bridgeMeta?: {
    binaryPath: string;
    bridgeRoundTripMs: number;
  };
}

export interface DesktopApi {
  isElectron: boolean;
  health: () => Promise<{ ok: boolean; binaryPath?: string; engine?: string }>;
  optimize: (payload: OptimizationInput) => Promise<ComparisonReport>;
}

declare global {
  interface Window {
    desktopApi?: DesktopApi;
  }
}
