import React, { useState } from "react";
import { ArrowRight, Play, RotateCcw, SlidersHorizontal } from "lucide-react";
import type { ConversationTurn } from "../types";
import { formatTokenPiece } from "../types";

interface ConsoleViewProps {
  turns: ConversationTurn[];
  loading: boolean;
  error: string | null;
  onSubmitPrompt: (
    prompt: string,
    params: { temperature: number; topK: number; maxTokens: number; maxHops: number }
  ) => Promise<void>;
  onClearTurns: () => void;
}

const SAMPLE_PROMPTS = [
  "what does BitNet b1.58 use?",
  "Bagaimana cara kerja Split-Brain di Android?",
  "Mengapa T-MAC cepat di CPU ARM?",
  "Apa keunggulan Gated Delta-Kalman?",
];

export const ConsoleView: React.FC<ConsoleViewProps> = ({
  turns,
  loading,
  error,
  onSubmitPrompt,
  onClearTurns,
}) => {
  const [prompt, setPrompt] = useState("");
  const [temperature, setTemperature] = useState(0.15);
  const [topK, setTopK] = useState(6);
  const [maxTokens, setMaxTokens] = useState(32);
  const [maxHops, setMaxHops] = useState(3);
  const [showControls, setShowControls] = useState(false);

  const handleRun = async (textToRun?: string) => {
    const q = (textToRun ?? prompt).trim();
    if (!q || loading) return;
    if (!textToRun) setPrompt("");
    await onSubmitPrompt(q, { temperature, topK, maxTokens, maxHops });
  };

  return (
    <div className="mx-auto flex w-full max-w-5xl flex-col gap-6">
      {/* Query composer */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <div className="mb-3 flex flex-wrap items-center justify-between gap-2">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Inference & Retrieval Prompt
            </h2>
            <p className="text-xs text-slate-500">
              Runs Clean-BPE encoding, Dentate Gyrus 512d + Krotov-Hopfield &amp; 2-hop causal bridge retrieval, Friston Epistemic Gate, and non-Transformer Holo-Delta-TRM 1.58-bit T-MAC generation.
            </p>
          </div>
          <div className="flex items-center gap-2">
            <button
              type="button"
              onClick={() => setShowControls((v) => !v)}
              className="inline-flex items-center gap-1.5 rounded-md border border-slate-200 bg-slate-50 px-2.5 py-1.5 text-xs font-medium text-slate-700 hover:bg-slate-100"
            >
              <SlidersHorizontal className="h-3.5 w-3.5" />
              Decoding ({temperature.toFixed(2)} / K={topK})
            </button>
            {turns.length > 0 && (
              <button
                type="button"
                onClick={onClearTurns}
                className="inline-flex items-center gap-1.5 rounded-md border border-slate-200 px-2.5 py-1.5 text-xs font-medium text-slate-600 hover:bg-slate-50"
              >
                <RotateCcw className="h-3.5 w-3.5" />
                Clear
              </button>
            )}
          </div>
        </div>

        {showControls && (
          <div className="mb-4 grid grid-cols-2 gap-4 border-y border-slate-200 py-3 sm:grid-cols-4">
            <label className="flex flex-col gap-1 text-xs">
              <span className="font-medium text-slate-700">
                Temperature <span className="font-mono text-slate-500">{temperature.toFixed(2)}</span>
              </span>
              <input
                type="range"
                min={0}
                max={1.2}
                step={0.05}
                value={temperature}
                onChange={(e) => setTemperature(Number(e.target.value))}
                className="accent-teal-700"
              />
            </label>
            <label className="flex flex-col gap-1 text-xs">
              <span className="font-medium text-slate-700">
                Top-K <span className="font-mono text-slate-500">{topK}</span>
              </span>
              <input
                type="range"
                min={1}
                max={16}
                step={1}
                value={topK}
                onChange={(e) => setTopK(Number(e.target.value))}
                className="accent-teal-700"
              />
            </label>
            <label className="flex flex-col gap-1 text-xs">
              <span className="font-medium text-slate-700">
                Max Tokens <span className="font-mono text-slate-500">{maxTokens}</span>
              </span>
              <input
                type="range"
                min={8}
                max={48}
                step={4}
                value={maxTokens}
                onChange={(e) => setMaxTokens(Number(e.target.value))}
                className="accent-teal-700"
              />
            </label>
            <label className="flex flex-col gap-1 text-xs">
              <span className="font-medium text-slate-700">
                Max Holo Hops <span className="font-mono text-slate-500">{maxHops}</span>
              </span>
              <input
                type="range"
                min={1}
                max={4}
                step={1}
                value={maxHops}
                onChange={(e) => setMaxHops(Number(e.target.value))}
                className="accent-teal-700"
              />
            </label>
          </div>
        )}

        <form
          onSubmit={(e) => {
            e.preventDefault();
            void handleRun();
          }}
          className="flex flex-col gap-3 sm:flex-row"
        >
          <input
            type="text"
            value={prompt}
            onChange={(e) => setPrompt(e.target.value)}
            placeholder="Ask a question in English or Indonesian (e.g. apa fungsi ECC-PQ-Holo?)"
            className="flex-1 rounded-md border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 placeholder:text-slate-400 focus:border-teal-700 focus:outline-none"
          />
          <button
            type="submit"
            disabled={loading || !prompt.trim()}
            className="inline-flex items-center justify-center gap-2 rounded-md bg-slate-900 px-4 py-2.5 text-sm font-medium text-white hover:bg-slate-800 disabled:cursor-not-allowed disabled:opacity-50"
          >
            <Play className="h-3.5 w-3.5" />
            {loading ? "Running..." : "Run Local Engine"}
          </button>
        </form>

        <div className="mt-3 flex flex-wrap items-center gap-x-3 gap-y-1.5 text-xs text-slate-500">
          <span>Quick queries:</span>
          {SAMPLE_PROMPTS.map((q) => (
            <button
              key={q}
              type="button"
              disabled={loading}
              onClick={() => void handleRun(q)}
              className="font-medium text-teal-800 underline decoration-teal-700/30 underline-offset-2 hover:text-teal-900 hover:decoration-teal-800 disabled:opacity-50"
            >
              {q}
            </button>
          ))}
        </div>

        {error && (
          <p className="mt-3 rounded-md border border-red-200 bg-red-50 px-3 py-2 text-xs text-red-700">
            {error}
          </p>
        )}
      </section>

      {/* Output stream */}
      {turns.length === 0 ? (
        <div className="rounded-lg border border-dashed border-slate-300 bg-white p-8 text-center">
          <p className="text-sm font-medium text-slate-700">
            No inference runs yet
          </p>
          <p className="mt-1 text-xs text-slate-500">
            Submit a prompt above or select a quick query to inspect real BPE segmentation, POPCNT-LSH similarity, ECC-PQ-Holo multi-hop trace, and 1.58-bit autoregressive output.
          </p>
        </div>
      ) : (
        <div className="flex flex-col gap-5">
          {turns.map((turn) => {
            const r = turn.response;
            return (
              <article
                key={turn.id}
                className="rounded-lg border border-slate-200 bg-white"
              >
                {/* Header */}
                <div className="flex flex-wrap items-center justify-between gap-2 border-b border-slate-200 px-5 py-3">
                  <div className="text-sm font-semibold text-slate-900">
                    {turn.prompt}
                  </div>
                  <div className="font-mono text-xs text-slate-500">
                    {r.memLookupUs.toFixed(1)} µs Holo · {r.genMs.toFixed(1)} ms LM ·{" "}
                    {r.tokPerSec.toFixed(1)} tok/s · {turn.timestamp}
                  </div>
                </div>

                {/* Split Brain Output: Grounded Holo Memory vs Raw 1.58b Autoregressive */}
                <div className="grid grid-cols-1 divide-y divide-slate-200 lg:grid-cols-2 lg:divide-x lg:divide-y-0">
                  <div className="p-5">
                    <div className="mb-2 flex items-center justify-between text-xs font-medium text-slate-500">
                      <span>ECC-PQ-Holo Grounded Retrieval</span>
                      <span className="font-mono">
                        {r.hopChain.length} hop{r.hopChain.length === 1 ? "" : "s"}
                      </span>
                    </div>
                    <p className="whitespace-pre-line text-sm leading-relaxed text-slate-900">
                      {r.answer}
                    </p>

                    {r.hopChain.length > 0 && (
                      <div className="mt-4 border-t border-slate-100 pt-3">
                        <div className="mb-1.5 text-xs font-medium text-slate-500">
                          Algebraic Multi-Hop Path
                        </div>
                        <div className="flex flex-col gap-1.5">
                          {r.hopChain.map((hop, idx) => (
                            <div
                              key={`${turn.id}-hop-${idx}`}
                              className="flex flex-wrap items-center gap-1.5 text-xs text-slate-700"
                            >
                              <span className="font-mono text-slate-400">
                                #{idx + 1}
                              </span>
                              <span className="font-medium text-slate-900">
                                {hop.from}
                              </span>
                              <ArrowRight className="h-3 w-3 shrink-0 text-slate-400" />
                              <span className="text-slate-800">{hop.to}</span>
                              {hop.eccRepaired && (
                                <span className="font-mono text-[11px] font-medium text-amber-700">
                                  · XOR ECC repaired
                                </span>
                              )}
                              {hop.resonated && (
                                <span className="font-mono text-[11px] font-medium text-teal-700">
                                  · Resonator cleaned
                                </span>
                              )}
                            </div>
                          ))}
                        </div>
                      </div>
                    )}
                  </div>

                  <div className="bg-slate-50/50 p-5">
                    <div className="mb-2 flex items-center justify-between text-xs font-medium text-slate-500">
                      <span>Holo-Delta-TRM Autoregressive Output</span>
                      <span className="font-mono">
                        {r.generatedTokenCount} tok · {r.avgRecursionLoops ? `${r.avgRecursionLoops.toFixed(2)} loops` : `T=${turn.params.temperature.toFixed(2)}`}
                      </span>
                    </div>
                    <pre className="min-h-[3.5rem] whitespace-pre-wrap break-words rounded-md border border-slate-200 bg-white p-3 font-mono text-xs leading-relaxed text-slate-800">
                      {r.autoregressiveOutput.trim() || "(EOS reached immediately)"}
                    </pre>
                    <p className="mt-2 text-[11px] leading-normal text-slate-500">
                      Unedited token stream from Fastfood Koopman + Gated Delta-Kalman + Entropy-Gated TRM via 2-Plane 1.58-bit T-MAC LUT (zero Self-Attention, zero backpropagation).
                    </p>
                  </div>
                </div>

                {/* Inspection Strip: BPE Tokens + POPCNT-LSH Candidates */}
                <div className="border-t border-slate-200 px-5 py-4">
                  <div className="grid grid-cols-1 gap-4 lg:grid-cols-2">
                    <div>
                      <div className="mb-2 text-xs font-medium text-slate-600">
                        Prompt BPE Subwords ({r.promptTokenCount})
                      </div>
                      <div className="flex flex-wrap gap-1 font-mono text-[11px]">
                        {r.promptTokens.map((t, i) => (
                          <span
                            key={`${turn.id}-pt-${i}`}
                            className="rounded border border-slate-200 bg-slate-50 px-1.5 py-0.5 text-slate-800"
                            title={`Token ID ${t.id}`}
                          >
                            {formatTokenPiece(t.piece)}
                            <span className="ml-1 text-slate-400">{t.id}</span>
                          </span>
                        ))}
                      </div>
                    </div>

                    <div>
                      <div className="mb-2 text-xs font-medium text-slate-600">
                        DG-Krotov + POPCNT-LSH Candidates
                      </div>
                      {r.memoryHits.length === 0 ? (
                        <p className="text-xs text-slate-500">
                          No LSH bucket candidates matched.
                        </p>
                      ) : (
                        <div className="overflow-x-auto">
                          <table className="w-full text-left text-xs">
                            <thead>
                              <tr className="border-b border-slate-200 text-slate-500">
                                <th className="pb-1.5 pr-3 font-medium">Sim</th>
                                <th className="pb-1.5 pr-3 font-medium">Ham</th>
                                <th className="pb-1.5 font-medium">Fact Triple</th>
                              </tr>
                            </thead>
                            <tbody className="divide-y divide-slate-100">
                              {r.memoryHits.map((hit) => (
                                <tr key={`${turn.id}-hit-${hit.id}`}>
                                  <td className="py-1.5 pr-3 font-mono font-medium text-teal-800">
                                    {(hit.similarity * 100).toFixed(1)}%
                                  </td>
                                  <td className="py-1.5 pr-3 font-mono text-slate-500">
                                    {hit.hamming}/256
                                  </td>
                                  <td className="py-1.5 text-slate-700">
                                    <span className="font-medium text-slate-900">
                                      {hit.subject}
                                    </span>{" "}
                                    {hit.relation} {hit.object}
                                  </td>
                                </tr>
                              ))}
                            </tbody>
                          </table>
                        </div>
                      )}
                    </div>
                  </div>
                </div>
              </article>
            );
          })}
        </div>
      )}
    </div>
  );
};
