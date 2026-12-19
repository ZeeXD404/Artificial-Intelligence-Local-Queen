export type WorkspaceTab = "umwelt" | "cortex" | "symbols" | "protocol";

export type SpawnKind = "spawn_food" | "spawn_hazard" | "spawn_shelter";

export interface EmittedToken {
  text: string;
  cosine: number;
  specificity: number;
}

export interface Neuromodulators {
  da: number;
  ne: number;
  ach: number;
  serotonin: number;
  predMse: number;
  forwardMse: number;
  predEma: number;
  epistemicDrive: number;
  pragmaticDrive: number;
  topDownActiveTicks: number;
}

export interface AgentTelemetry {
  x: number;
  y: number;
  vx: number;
  vy: number;
  theta: number;
  energy: number;
  integrity: number;
  invertedPhysics: boolean;
  goodEaten: number;
  badHit: number;
  wallHits: number;
  shelterTicks: number;
  chosenAction: number;
  chosenActionCode: string;
}

export interface ActionEfeEval {
  action: number;
  code: string;
  pragmatic: number;
  epistemic: number;
  habit: number;
  total: number;
}

export interface TrajectoryPoint {
  x: number;
  y: number;
}

export interface WorldEntityState {
  kind: number; // 0 = Alpha, 1 = Beta, 2 = Gamma (Shelter)
  x: number;
  y: number;
  radius: number;
}

export interface LearnedSymbol {
  text: string;
  specificity: number;
  usage: number;
  valence?: number;
  modStrength?: number;
  isModifier?: boolean;
}

export interface CognitiveMapState {
  size: number;
  estX: number;
  estY: number;
  estTheta: number;
  cells: number[];
}

export interface CausalLink {
  from: string;
  to: string;
  weight: number;
}

export interface TraceSample {
  tick: number;
  predMse: number;
  energy: number;
  integrity: number;
  da: number;
  ne: number;
}

export interface BrainState {
  ok: boolean;
  error?: string;
  paused: boolean;
  ticksLived: number;
  swrReplaysTotal: number;
  hippocampusCount: number;
  lastEvent: string;
  utterance: string;
  isGroundedLanguage: boolean;
  emittedTokens: EmittedToken[];
  neuromodulators: Neuromodulators;
  agent: AgentTelemetry;
  cognitiveMap?: CognitiveMapState;
  sensors: number[];
  predictedSensors: number[];
  z1: number[];
  z2: number[];
  actionEfe: ActionEfeEval[];
  imaginedPath: TrajectoryPoint[];
  entities: WorldEntityState[];
  learnedSymbols: LearnedSymbol[];
  causalLinks?: CausalLink[];
  recalledCausal?: string[];
  trace: TraceSample[];
}

export interface InteractResponse {
  ok: boolean;
  error?: string;
  input: string;
  knownWordHits: number;
  boundCount: number;
  utterance: string;
  isGroundedLanguage: boolean;
  prevAction: string;
  shiftedAction: string;
  da: number;
  ne: number;
  ticksLived: number;
  recalledCausal?: string[];
}

export interface SwrSleepResponse {
  ok: boolean;
  error?: string;
  replaysDone?: number;
  swrReplaysTotal?: number;
}

export interface CaregiverEvent {
  id: string;
  input: string;
  rewardSignal: number;
  bindWords: boolean;
  utterance: string;
  isGroundedLanguage: boolean;
  knownWordHits: number;
  boundCount: number;
  prevAction: string;
  shiftedAction: string;
  ticksLived: number;
}
