import { useState } from "react";
import { Send } from "lucide-react";
import type { BrainState, CaregiverEvent } from "../types";

interface SymbolGroundingViewProps {
  state: BrainState;
  busy: boolean;
  events: CaregiverEvent[];
  onInteract: (text: string, rewardSignal: number, bindWords: boolean) => Promise<void>;
}

export function SymbolGroundingView({
  state,
  busy,
  events,
  onInteract,
}: SymbolGroundingViewProps) {
  const [probeText, setProbeText] = useState("");
  const maxSpec = Math.max(1e-5, ...state.learnedSymbols.map((s) => s.specificity));

  const handleProbe = async (e: React.FormEvent) => {
    e.preventDefault();
    const txt = probeText.trim();
    if (!txt) return;
    await onInteract(txt, 0, false);
  };

  return (
    <div className="space-y-6">
      <div className="grid grid-cols-1 gap-6 lg:grid-cols-12">
        {/* Learned Symbols Table */}
        <section className="rounded-lg border border-slate-200 bg-white p-5 lg:col-span-7">
          <div className="flex flex-wrap items-center justify-between gap-2">
            <div>
              <h2 className="text-sm font-semibold text-slate-900">
                Cross-Situational Symbol Specificity (Zero Stopword List)
              </h2>
              <p className="mt-0.5 text-xs text-slate-500">
                Words heard across invariant contexts develop high cortical deviation specificity; frequent filler words collapse toward baseline.
              </p>
            </div>
            <span className="font-mono text-xs tabular-nums text-slate-500">
              {state.learnedSymbols.length} bound units
            </span>
          </div>

          {state.learnedSymbols.length === 0 ? (
            <div className="mt-4 rounded border border-slate-200 bg-slate-50 p-6 text-center text-xs text-slate-500">
              No human symbols bound yet. Speak to the agent in Live Umwelt or run the noisy multi-word protocol to observe contrastive specificity emergence.
            </div>
          ) : (
            <div className="mt-4 max-h-[420px] overflow-y-auto">
              <table className="w-full text-left text-xs">
                <thead className="sticky top-0 bg-white">
                  <tr className="border-b border-slate-200 text-slate-500">
                    <th className="py-2 font-medium">Symbol</th>
                    <th className="py-2 font-medium">Specificity ||Δz1||</th>
                    <th className="py-2 text-right font-medium">Exposures</th>
                    <th className="py-2 text-right font-medium">Gate</th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100 font-mono tabular-nums">
                  {state.learnedSymbols.map((sym) => {
                    const ratio = sym.specificity / maxSpec;
                    const active = state.learnedSymbols.length < 3 || ratio >= 0.42;
                    return (
                      <tr key={sym.text} className="text-slate-700">
                        <td className="py-2 pr-3 font-semibold text-slate-900">{sym.text}</td>
                        <td className="py-2 pr-3">
                          <div className="flex items-center gap-2.5">
                            <div className="h-2 w-28 overflow-hidden rounded-sm bg-slate-100">
                              <div
                                className={`h-full ${active ? "bg-cyan-600" : "bg-slate-400"}`}
                                style={{ width: `${Math.min(100, ratio * 100)}%` }}
                              />
                            </div>
                            <span>{sym.specificity.toFixed(4)}</span>
                          </div>
                        </td>
                        <td className="py-2 text-right">{sym.usage.toFixed(0)}</td>
                        <td className="py-2 text-right">
                          <span className={active ? "text-cyan-700" : "text-slate-400"}>
                            {active ? "Active" : "Filtered"}
                          </span>
                        </td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>
          )}
        </section>

        {/* Top-Down Motor Steering Probe */}
        <section className="flex flex-col justify-between rounded-lg border border-slate-200 bg-white p-5 lg:col-span-5">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Top-Down Linguistic Priming Probe
            </h2>
            <p className="mt-0.5 text-xs text-slate-500">
              Inject a learned phrase into prefrontal expectation (Z2 → Z1) without updating vocabulary weights to measure motor action shifts.
            </p>

            <form onSubmit={handleProbe} className="mt-4 flex gap-2">
              <label htmlFor="probe-word" className="sr-only">
                Probe phrase
              </label>
              <input
                id="probe-word"
                type="text"
                value={probeText}
                onChange={(e) => setProbeText(e.target.value)}
                placeholder="Probe phrase (e.g. makanan or bahaya)"
                className="min-w-0 flex-1 rounded-md border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 placeholder:text-slate-400 focus:border-cyan-600 focus:outline-none"
              />
              <button
                type="submit"
                disabled={busy || !probeText.trim()}
                className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-4 py-2 text-xs font-medium text-white whitespace-nowrap hover:bg-slate-800 disabled:opacity-50"
              >
                <Send className="h-3.5 w-3.5" />
                Probe
              </button>
            </form>

            <div className="mt-4 rounded border border-slate-200 bg-slate-50 p-3 text-xs">
              <div className="flex justify-between text-slate-600">
                <span>Top-down priming window</span>
                <span className="font-mono tabular-nums text-slate-900">
                  {state.neuromodulators.topDownActiveTicks} ticks remaining
                </span>
              </div>
              <div className="mt-1.5 flex justify-between text-slate-600">
                <span>Current emergent utterance</span>
                <span className="font-mono font-semibold text-slate-900">
                  {state.utterance || "—"}
                </span>
              </div>
            </div>

            <div className="mt-5">
              <h3 className="text-xs font-semibold text-slate-800">Recent Speech Exchanges</h3>
              {events.length === 0 ? (
                <p className="mt-2 text-xs text-slate-500">No caregiver exchanges recorded in this session yet.</p>
              ) : (
                <div className="mt-2 space-y-2 max-h-60 overflow-y-auto">
                  {events.slice(0, 8).map((ev) => (
                    <div
                      key={ev.id}
                      className="rounded border border-slate-200 bg-slate-50 px-3 py-2 text-xs"
                    >
                      <div className="flex items-center justify-between text-slate-500 font-mono tabular-nums">
                        <span>t={ev.ticksLived} · {ev.bindWords ? "bind" : "probe"}</span>
                        <span>{ev.prevAction} → {ev.shiftedAction}</span>
                      </div>
                      <div className="mt-1 text-slate-800">
                        Input: <span className="font-mono">{ev.input}</span>
                      </div>
                      <div className="mt-0.5 text-slate-600">
                        Response: <span className="font-mono font-medium text-slate-900">{ev.utterance}</span>{" "}
                        ({ev.isGroundedLanguage ? "grounded" : "pre-linguistic"})
                      </div>
                    </div>
                  ))}
                </div>
              )}
            </div>
          </div>
        </section>
      </div>
    </div>
  );
}
