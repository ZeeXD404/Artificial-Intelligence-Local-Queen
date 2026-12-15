export type WorkspaceTab = "console" | "memory" | "core";

export interface FactRecord {
  id: number;
  subject: string;
  relation: string;
  object: string;
}

export interface EngineStats {
  ok: boolean;
  arch?: string;
  vocabSize: number;
  bpeMerges: number;
  loopCount: number;
  hiddenDim: number;
  featureDim?: number;
  core158Bytes: number;
  totalModelBytes: number;
  holoRamBytes: number;
  activeFacts: number;
  saturationPct: number;
  eccRepairs: number;
  resonatorRefinements?: number;
  unlearns: number;
  trainLoss: number;
  unseenPpl?: number;
  trainSec: number;
  facts: FactRecord[];
}

export interface TokenPiece {
  id: number;
  piece: string;
}

export interface MemoryHit {
  id: number;
  subject: string;
  relation: string;
  object: string;
  hamming: number;
  similarity: number;
}

export interface HopStep {
  from: string;
  to: string;
  eccRepaired: boolean;
  resonated?: boolean;
}

export interface ChatResponse {
  ok: boolean;
  error?: string;
  answer: string;
  autoregressiveOutput: string;
  epistemicGap?: boolean;
  retrievalConfidence?: number;
  promptTokenCount: number;
  generatedTokenCount: number;
  avgRecursionLoops?: number;
  memLookupUs: number;
  genMs: number;
  tokPerSec: number;
  promptTokens: TokenPiece[];
  generatedTokens: TokenPiece[];
  memoryHits: MemoryHit[];
  hopChain: HopStep[];
}

export interface ConsolidateResponse {
  ok: boolean;
  error?: string;
  factsExtracted?: number;
  consolidateMs?: number;
  activeFacts?: number;
  saturationPct?: number;
}

export interface ConversationTurn {
  id: string;
  prompt: string;
  params: {
    temperature: number;
    topK: number;
    maxTokens: number;
    maxHops: number;
  };
  response: ChatResponse;
  timestamp: string;
}

export interface TokenizeResponse {
  ok: boolean;
  count: number;
  tokens: TokenPiece[];
}

export function formatBytes(bytes: number): string {
  if (!Number.isFinite(bytes) || bytes <= 0) return "0 B";
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
  return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
}

export function formatTokenPiece(piece: string): string {
  return piece
    .replace(/\n/g, "↵")
    .replace(/\t/g, "⇥")
    .replace(/ /g, "·");
}
