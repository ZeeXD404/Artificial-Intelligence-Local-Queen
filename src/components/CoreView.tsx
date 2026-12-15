import React, { useState } from "react";
import { RefreshCw } from "lucide-react";
import type { EngineStats, TokenizeResponse } from "../types";
import { formatBytes, formatTokenPiece } from "../types";

interface CoreViewProps {
  stats: EngineStats | null;
  busy: boolean;
  onTokenize: (text: string) => Promise<TokenizeResponse>;
  onRetrain: (alpha: number) => Promise<{
    ok: boolean;
    trainLoss?: number;
    unseenPpl?: number;
    trainSec?: number;
    vocabSize?: number;
  }>;
}

export const CoreView: React.FC<CoreViewProps> = ({
  stats,
  busy,
  onTokenize,
  onRetrain,
}) => {
  const [sampleText, setSampleText] = useState(
    "Split-Brain Edge AI separates Temporal Holographic State-Space from ECC-PQ-Holo."
  );
  const [tokResult, setTokResult] = useState<TokenizeResponse | null>(null);
  const [tokLoading, setTokLoading] = useState(false);
  const [ridgeAlpha, setRidgeAlpha] = useState(12.0);
  const [retrainMsg, setRetrainMsg] = useState<string | null>(null);

  const handleTokenize = async (e: React.FormEvent) => {
    e.preventDefault();
    setTokLoading(true);
    try {
      const res = await onTokenize(sampleText);
      setTokResult(res);
    } finally {
      setTokLoading(false);
    }
  };

  const handleRetrain = async () => {
    setRetrainMsg(null);
    const res = await onRetrain(ridgeAlpha);
    if (res.ok) {
      setRetrainMsg(
        `Refit Clean-BPE + Holo-Delta-TRM Ridge (alpha=${ridgeAlpha}) in ${res.trainSec?.toFixed(2) ?? "?"}s (unseen PPL ${res.unseenPpl?.toFixed(2) ?? "?"}, vocab ${res.vocabSize ?? "?"}).`
      );
    }
  };

  return (
    <div className="mx-auto flex w-full max-w-5xl flex-col gap-6">
      {/* Architecture & Footprint Summary */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <div className="mb-4 flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Non-Transformer Holo-Delta-TRM Core & Footprint
            </h2>
            <p className="text-xs text-slate-500">
              {stats?.arch ?? "Holo-Delta-TRM + Fastfood Koopman + 2-Plane T-MAC LUT"} · measured directly from persistent C++ binary state.
            </p>
          </div>
          <div className="flex items-center gap-2">
            <select
              value={ridgeAlpha}
              onChange={(e) => setRidgeAlpha(Number(e.target.value))}
              className="rounded-md border border-slate-300 bg-white px-2.5 py-1.5 text-xs text-slate-800 focus:border-teal-700 focus:outline-none"
            >
              <option value={6.0}>Ridge alpha=6.0 (~9s)</option>
              <option value={12.0}>Ridge alpha=12.0 (~9s)</option>
              <option value={20.0}>Ridge alpha=20.0 (~9s)</option>
            </select>
            <button
              type="button"
              disabled={busy}
              onClick={() => void handleRetrain()}
              className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
            >
              <RefreshCw className={`h-3.5 w-3.5 ${busy ? "animate-spin" : ""}`} />
              {busy ? "Solving..." : "Refit Analytic Core"}
            </button>
          </div>
        </div>

        <div className="grid grid-cols-2 gap-4 border-t border-slate-200 pt-4 sm:grid-cols-3 lg:grid-cols-6">
          <div>
            <div className="text-[11px] font-medium text-slate-500">1.58b T-MAC LUT</div>
            <div className="mt-1 font-mono text-base font-semibold text-slate-900">
              {formatBytes(stats?.core158Bytes ?? 0)}
            </div>
          </div>
          <div>
            <div className="text-[11px] font-medium text-slate-500">Total Core RAM</div>
            <div className="mt-1 font-mono text-base font-semibold text-slate-900">
              {formatBytes(stats?.totalModelBytes ?? 0)}
            </div>
          </div>
          <div>
            <div className="text-[11px] font-medium text-slate-500">Clean-BPE Vocab</div>
            <div className="mt-1 font-mono text-base font-semibold text-slate-900">
              {stats?.vocabSize ?? 0} ({stats?.bpeMerges ?? 0} merges)
            </div>
          </div>
          <div>
            <div className="text-[11px] font-medium text-slate-500">Koopman-SSM</div>
            <div className="mt-1 font-mono text-base font-semibold text-slate-900">
              D={stats?.hiddenDim ?? 64} · F={stats?.featureDim ?? 961}
            </div>
          </div>
          <div>
            <div className="text-[11px] font-medium text-slate-500">Unseen PPL</div>
            <div className="mt-1 font-mono text-base font-semibold text-slate-900">
              {stats?.unseenPpl ? stats.unseenPpl.toFixed(2) : "—"}
            </div>
          </div>
          <div>
            <div className="text-[11px] font-medium text-slate-500">ECC / Resonator</div>
            <div className="mt-1 font-mono text-base font-semibold text-slate-900">
              {stats?.eccRepairs ?? 0} / {stats?.resonatorRefinements ?? 0}
            </div>
          </div>
        </div>

        {retrainMsg && (
          <p className="mt-4 rounded-md border border-teal-200 bg-teal-50 px-3 py-2 text-xs text-teal-900">
            {retrainMsg}
          </p>
        )}
      </section>

      {/* Interactive BPE Tokenizer */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <h2 className="text-sm font-semibold text-slate-900">
          Interactive Clean-BPE Subword Tokenizer
        </h2>
        <p className="mt-0.5 text-xs text-slate-500">
          Word- and punctuation-bounded BPE merge table (256 raw bytes + 4 control tokens + {stats?.bpeMerges ?? 380} learned merges without cross-newline/punctuation artifacts).
        </p>

        <form onSubmit={handleTokenize} className="mt-4 flex flex-col gap-3 sm:flex-row">
          <input
            type="text"
            value={sampleText}
            onChange={(e) => setSampleText(e.target.value)}
            className="flex-1 rounded-md border border-slate-300 px-3 py-2 font-mono text-xs text-slate-900 focus:border-teal-700 focus:outline-none"
          />
          <button
            type="submit"
            disabled={tokLoading}
            className="rounded-md border border-slate-300 bg-slate-50 px-4 py-2 text-xs font-medium text-slate-800 hover:bg-slate-100 disabled:opacity-50"
          >
            {tokLoading ? "Tokenizing..." : "Inspect Subwords"}
          </button>
        </form>

        {tokResult && (
          <div className="mt-4 border-t border-slate-100 pt-3">
            <div className="mb-2 font-mono text-xs text-slate-500">
              {tokResult.count} tokens produced
            </div>
            <div className="flex flex-wrap gap-1.5 font-mono text-xs">
              {tokResult.tokens.map((t, idx) => (
                <span
                  key={`${idx}-${t.id}`}
                  className="rounded border border-slate-200 bg-slate-50 px-2 py-1 text-slate-900"
                >
                  {formatTokenPiece(t.piece)}{" "}
                  <span className="text-slate-400">#{t.id}</span>
                </span>
              ))}
            </div>
          </div>
        )}
      </section>

      {/* Honest Scope & Engineering Boundaries */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <h2 className="text-sm font-semibold text-slate-900">
          Non-Transformer Design & Real Limits
        </h2>
        <div className="mt-3 grid grid-cols-1 gap-4 text-xs leading-relaxed text-slate-600 sm:grid-cols-2">
          <div>
            <div className="font-semibold text-slate-900">
              How it differs from Transformer LLMs
            </div>
            <ul className="mt-1.5 list-disc space-y-1 pl-4">
              <li>
                Zero Self-Attention (<span className="font-mono text-slate-800">O(D log D)</span>{" "}
                Fastfood Koopman RFF + 3-timescale state-space +{" "}
                <span className="font-mono text-slate-800">Annealed Resonator ECC-PQ-Holo</span> memory).
              </li>
              <li>
                Multiplication-free <span className="font-mono text-slate-800">2-Plane 1.58-bit T-MAC LUT</span>{" "}
                readout solved analytically via Cholesky Ridge (<span className="font-mono text-slate-800">~9s</span> full fit,{" "}
                continual update without catastrophic forgetting).
              </li>
              <li>
                <span className="font-mono text-slate-800">Gated Delta-Kalman</span> associative matrix +{" "}
                <span className="font-mono text-slate-800">Entropy-Gated TRM</span> contractive loops (up to 4x depth only when uncertain).
              </li>
            </ul>
          </div>
          <div>
            <div className="font-semibold text-slate-900">
              Honest knowledge & fluency scope
            </div>
            <ul className="mt-1.5 list-disc space-y-1 pl-4">
              <li>
                Without web-scale pre-training corpora, open-ended prose only reflects the local disk corpus and facts stored in{" "}
                <span className="font-mono text-slate-800">ECC-PQ-Holo</span>.
              </li>
              <li>
                No cloud LLM APIs are called behind the scenes—all tokens and memory paths come strictly from the local C++ engine.
              </li>
            </ul>
          </div>
        </div>
      </section>
    </div>
  );
};
