export type WorkspaceTab = "umwelt" | "cortex" | "symbols" | "reasoning" | "protocol";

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

export interface BioCircuitsStatus {
  cbMse: number;
  trnMean: number;
  trnMax: number;
  amygdalaThreat: number;
  tbAgreement?: number;
  tbConsensusConf?: number;
  kuramotoR?: number;
  astroMean?: number;
  canError?: number;
  bgGo?: number;
  bgNoGo?: number;
  fiveHtHorizon?: number;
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
  visionOccluded?: boolean;
  goodEaten: number;
  badHit: number;
  wallHits: number;
  shelterTicks: number;
  chosenAction: number;
  chosenActionCode: string;
}

export interface MultimodalStatus {
  visionEnergy: number;
  olfactionEnergy: number;
  acousticEnergy: number;
  visionOccluded: boolean;
}

export interface WorkingMemorySlot {
  slot: number;
  summary: string;
  salience: number;
  valence: number;
  locked: boolean;
  age: number;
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
  emergentRole?: "OP" | "LOC" | "OBJ" | "BND";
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

export interface CtgwStreamReport {
  name: string;
  drive: number;
  activation: number;
  phase: number;
  ignited: boolean;
  summary: string;
}

export interface CtgwState {
  globalIgnition: number;
  kuramotoR: number;
  dominantStream: number;
  dominantName: string;
  abstained: boolean;
  settles: number;
  streams: CtgwStreamReport[];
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
  bioCircuits?: BioCircuitsStatus;
  multimodal?: MultimodalStatus;
  agent: AgentTelemetry;
  cognitiveMap?: CognitiveMapState;
  sensors: number[];
  predictedSensors: number[];
  z1: number[];
  z2: number[];
  z3?: number[];
  workingMemory?: WorkingMemorySlot[];
  actionEfe: ActionEfeEval[];
  imaginedPath: TrajectoryPoint[];
  entities: WorldEntityState[];
  learnedSymbols: LearnedSymbol[];
  causalLinks?: CausalLink[];
  recalledCausal?: string[];
  trace: TraceSample[];
  architecture?: ArchitectureTelemetry;
  ctgw?: CtgwState;
  memory?: MemoryTelemetry;
  brocaWernicke?: BrocaWernickeTelemetry;
  planner?: PlannerTelemetry;
  reasoning?: ReasoningState;
}

export interface ArchitectureTelemetry {
  version: string;
  simdArch?: string;
  amygdalaMode?: number;
  z1Dim: number;
  z2Dim: number;
  z3Dim?: number;
  hDim: number;
  dendriteBranches?: number;
  activeBranch?: number;
  granDim: number;
  vsaDim: number;
  hippoCap: number;
  maxSyms: number;
  epropTimescales: number;
  alifEnabled?: boolean;
  corticalNeurons?: number;
  neocortexNeurons?: number;
  hippoSheetNeurons?: number;
  passiveBankNeurons?: number;
  activePct?: number;
  microcortexNeurons?: number;
  ternaryNeurons?: number;
  int4Neurons?: number;
  totalNeurons?: number;
  totalSynapses?: number;
  stateBytes: number;
  budgetBytes: number;
}

export interface MemoryTelemetry {
  neocortexNeurons?: number;
  neocortexStored?: number;
  neocortexBytes?: number;
  neocortexWrites?: number;
  neocortexQueries?: number;
  neocortexSweeps?: number;
  neocortexLastSim?: number;
  neocortexLastVal?: number;
  neocortexEnergy?: number;
  neocortexResidual?: number;
  neocortexConcepts?: number;
  hippoSheetNeurons?: number;
  hippoSheetStored?: number;
  hippoSheetBytes?: number;
  hippoSheetWrites?: number;
  hippoSheetQueries?: number;
  hippoSheetSweeps?: number;
  hippoSheetLastSim?: number;
  hippoSheetLastVal?: number;
  hippoSheetEnergy?: number;
  hippoSheetConcepts?: number;
  lastEvPred?: string;
  lastEvSim?: number;
  sdmSlots: number;
  sdmDim: number;
  sdmBytes: number;
  activeSlots: number;
  totalWrites: number;
  totalOverwrites: number;
  totalQueries: number;
  lastWriteUs: number;
  sdmLastPred?: string;
  sdmLastSim?: number;
  microcortexBytes?: number;
  microcortexStored?: number;
  microcortexCap?: number;
  microcortexWrites?: number;
  microcortexQueries?: number;
  microcortexLastSim?: number;
  microcortexLastVal?: number;
  ternaryBytes?: number;
  ternaryStored?: number;
  ternaryCap?: number;
  ternaryWrites?: number;
  ternaryQueries?: number;
  ternaryLastSim?: number;
  ternaryLastVal?: number;
  int4Bytes?: number;
  int4Stored?: number;
  int4Cap?: number;
  int4Concepts?: number;
  int4Queries?: number;
  ssmSteps?: number;
  ssmEnergy?: number;
  ssmBytes?: number;
}

export interface BrocaWernickeTelemetry {
  lexiconSize: number;
  thoughtDims: number;
  roles: number;
  lmVocabSize: number;
  lmSeqsTrained: number;
  lmBytes: number;
  conceptualizerUpdates?: number;
  conceptualizerAccEma?: number;
  lastIntent?: string;
  lastTopic?: string;
  totalUtterances: number;
  totalRepairs: number;
  totalAbstains: number;
  lastText: string;
  lastRoles: string;
  lastSource: string;
  lastMinFid: number;
  lastResidual: number;
  lastRepairs: number;
  lastAbstained: boolean;
  lastLmNext: string;
  titansTurns?: number;
  titansSlots?: number;
  titansMaxSlots?: number;
  titansLastNuance?: string;
  titansSurprise?: number;
}

export interface PlannerTelemetry {
  depth: number;
  beamWidth: number;
  prunedBranches: number;
  escalations?: number;
}

export interface RuleEntry {
  ante: string;
  cons: string;
  negated: boolean;
  conf: number;
}

export interface FactEntry {
  fact: string;
  truth: boolean;
}

export interface ProofResult {
  entailed: boolean;
  contradicted: boolean;
  depth: number;
  backtracks: number;
  confidence: number;
  sdmChecked?: number;
  sdmConfirmed?: number;
  sdmSim?: number;
  resolvedStart: string;
  resolvedGoal: string;
  goalNegated: boolean;
  note: string;
  path: string[];
}

export interface DiscoveredTheoryLaw {
  ante: string;
  cons: string;
  nominalConf: number;
  support: number;
  hasSplit: boolean;
  confounder: string;
  condPosProb: number;
  condNegProb: number;
}

export interface ReasoningState {
  ruleCount: number;
  factCount: number;
  anaphoraRef: string;
  rules: RuleEntry[];
  facts: FactEntry[];
  lastProof: ProofResult;
  theoryObservations?: number;
  theorySplits?: number;
  theoryLawCount?: number;
  theoryLaws?: DiscoveredTheoryLaw[];
}

export interface SdmTestResponse {
  ok: boolean;
  op: string;
  items: number;
  recallPct: number;
  overwritePct: number;
  avgWriteUs: number;
  activeSlots: number;
  stateBytes: number;
  error?: string;
}

export interface MicrocortexTestResponse {
  ok: boolean;
  op: string;
  totalNeurons: number;
  totalSynapses: number;
  stored: number;
  cleanPct: number;
  noisyPct: number;
  avgWriteUs: number;
  avgQueryUs: number;
  stateBytes: number;
  error?: string;
}

export interface TernaryTestResponse {
  ok: boolean;
  op: string;
  totalNeurons: number;
  totalSynapses: number;
  stored: number;
  cleanPct: number;
  noisyPct: number;
  avgWriteUs: number;
  avgQueryUs: number;
  simdArch?: string;
  stateBytes: number;
  error?: string;
}

export interface SsmTestResponse {
  ok: boolean;
  op: string;
  delay: number;
  accPct: number;
  usPerToken: number;
  stateBytes: number;
  error?: string;
}

export interface FhrrTestResponse {
  ok: boolean;
  op: string;
  depth: number;
  exactHits: number;
  accPct: number;
  minSim: number;
  vsaDim: number;
  error?: string;
}

export interface Int4TestResponse {
  ok: boolean;
  op: string;
  totalNeurons: number;
  totalSynapses: number;
  stored: number;
  cleanPct: number;
  noisyPct: number;
  avgWriteUs: number;
  avgQueryUs: number;
  stateBytes: number;
  error?: string;
}

export interface IngestKnowledgeResponse {
  ok: boolean;
  op: string;
  slot: number;
  key: string;
  int4Concepts: number;
  int4Stored: number;
  error?: string;
}

export interface KnowledgeQueryResponse {
  ok: boolean;
  op: string;
  found: boolean;
  key: string;
  value: string;
  sim: number;
  int4Queries: number;
  morphedStem?: string;
  error?: string;
}

export interface ThinkSpeakResponse {
  ok: boolean;
  op: string;
  text: string;
  roles: string;
  source: string;
  intent?: string;
  parseConf: number;
  matchedTokens: number;
  minFid: number;
  residual: number;
  repairs: number;
  abstained: boolean;
  kbKey: string;
  kbValue: string;
  kbSim: number;
  error?: string;
}

export interface ThoughtSpeakTestResponse {
  ok: boolean;
  op: string;
  zeroShotEmPct: number;
  slipSemOkPct: number;
  repairs: number;
  maxResidual: number;
  usPerToken: number;
  sampleRepair: string;
  error?: string;
}

export interface BrocaMonitorTestResponse {
  ok: boolean;
  op: string;
  eta: number;
  noMonHallucPct: number;
  monExactPct: number;
  monAbstainPct: number;
  monHallucPct: number;
  error?: string;
}

export interface NeuralConceptTestResponse {
  ok: boolean;
  op: string;
  preMeanFacetPct: number;
  postMeanFacetPct: number;
  actionAccPct: number;
  updates: number;
  stateBytes: number;
  error?: string;
}

export interface LmCoherenceTestResponse {
  ok: boolean;
  op: string;
  ambigSteerExactPct: number;
  adjRepeatPct: number;
  vocabSize: number;
  error?: string;
}

export interface SsmLmTrainResponse {
  ok: boolean;
  op: string;
  loss: number;
  lmVocabSize: number;
  lmSeqsTrained: number;
  lexiconSize: number;
  error?: string;
}

export interface SsmLmCompleteResponse {
  ok: boolean;
  op: string;
  prompt: string;
  completion: string;
  topProb: number;
  lmVocabSize: number;
  error?: string;
}

export interface TitansTestResponse {
  ok: boolean;
  op: string;
  recall64TPct: number;
  correctionOverwritePct: number;
  nuanceAccPct: number;
  usPerTurn: number;
  stateBytes: number;
  error?: string;
}

export interface AnalogyTestResponse {
  ok: boolean;
  op: string;
  analogyAccPct: number;
  novelBlendPct: number;
  coherentBlendPct: number;
  pairsTested: number;
  usPerAnalogy: number;
  error?: string;
}

export interface TheoryTestResponse {
  ok: boolean;
  op: string;
  causalDagF1Pct: number;
  disjointAbductionPct: number;
  popperRevisionPct: number;
  splitsTriggered: number;
  msElapsed: number;
  error?: string;
}

export interface MorphemeTestResponse {
  ok: boolean;
  op: string;
  oovStemAccPct: number;
  oovRoleAccPct: number;
  monoOccAccPct: number;
  threeColConsensusPct: number;
  usPerSample: number;
  error?: string;
}

export interface AbduceObserveResponse {
  ok: boolean;
  op: string;
  observations: number;
  newSplits: number;
  totalSplits: number;
  ruleCount: number;
  abduced: string;
  abductionScore: number;
  abductionNote: string;
  abductionPath: string[];
  laws: DiscoveredTheoryLaw[];
  error?: string;
}

export interface AnalogySolveResponse {
  ok: boolean;
  op: string;
  found: boolean;
  answer: string;
  score: number;
  runnerUp: string;
  candidatesChecked: number;
  error?: string;
}

export interface CreativeBlendResponse {
  ok: boolean;
  op: string;
  found: boolean;
  synthesis: string;
  bridge: string;
  novelty: number;
  coherence: number;
  candidatesExplored: number;
  error?: string;
}

export interface HierPcKuramotoTestResponse {
  ok: boolean;
  op: string;
  msePre: number;
  msePost: number;
  retentionPct: number;
  kuramotoCoherentR: number;
  kuramotoChimericR: number;
  astroMean: number;
  z3MeanAbs: number;
  msElapsed: number;
  error?: string;
}

export interface BgCanTestResponse {
  ok: boolean;
  op: string;
  canMeanError: number;
  bgGo: number;
  bgNoGo: number;
  fiveHtHorizon: number;
  mapSize: number;
  msElapsed: number;
  error?: string;
}

export interface DoCalculusTestResponse {
  ok: boolean;
  op: string;
  pObsTrue: number;
  pObsFalse: number;
  pDoTrue: number;
  pDoFalse: number;
  ace: number;
  simpsonReversed: boolean;
  cfFactual: number;
  cfCounterfactual: number;
  cfDelta: number;
  detectedConfounder: string;
  msElapsed: number;
  error?: string;
}

export interface Titans128TestResponse {
  ok: boolean;
  op: string;
  turns: number;
  entities: number;
  recall128TPct: number;
  correctionOverwritePct: number;
  nuanceAccPct: number;
  usPerTurn: number;
  stateBytes: number;
  error?: string;
}

export interface SelSsm3TestResponse {
  ok: boolean;
  op: string;
  layers: number;
  hiddenDim: number;
  thoughtDim: number;
  steerExactPct: number;
  adjRepeatPct: number;
  vocabSize: number;
  stateBytes: number;
  msElapsed: number;
  error?: string;
}

export interface ActiveCortexTestResponse {
  ok: boolean;
  op: string;
  totalNeurons: number;
  hippoNeurons: number;
  neocortexNeurons: number;
  passiveNeurons: number;
  totalSynapses: number;
  stored: number;
  cleanPct: number;
  noisyPct: number;
  swrConsolidated: number;
  swrLosslessPct: number;
  avgWriteUs: number;
  avgQueryUs: number;
  stateBytes: number;
  error?: string;
}

export interface CtgwUnifiedTestResponse {
  ok: boolean;
  op: string;
  streams: number;
  passedCases: number;
  totalCases: number;
  accPct: number;
  kuramotoBodyR: number;
  kuramotoAbstainR: number;
  msElapsed: number;
  error?: string;
}

export interface DoQueryResponse {
  ok: boolean;
  op: string;
  x: string;
  xVal: boolean;
  y: string;
  pObs: number;
  pDo: number;
  ace: number;
  confounders: string[];
  error?: string;
}

export interface CounterfactualQueryResponse {
  ok: boolean;
  op: string;
  found: boolean;
  factualProb: number;
  counterfactualProb: number;
  delta: number;
  matchedEpisodes: number;
  confounders: string[];
  error?: string;
}

export interface ReasonOpResponse {
  ok: boolean;
  op?: string;
  error?: string;
  entailed?: boolean;
  contradicted?: boolean;
  depth?: number;
  backtracks?: number;
  confidence?: number;
  sdmChecked?: number;
  sdmConfirmed?: number;
  sdmSim?: number;
  resolvedStart?: string;
  resolvedGoal?: string;
  goalNegated?: boolean;
  note?: string;
  path?: string[];
  ruleCount?: number;
  factCount?: number;
  anaphoraRef?: string;
  sdmWrites?: number;
  sdmOverwrites?: number;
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
