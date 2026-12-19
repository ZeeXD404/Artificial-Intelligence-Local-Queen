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
  const nonModSpecs = state.learnedSymbols
    .filter((s) => !s.isModifier)
    .map((s) => s.specificity);
  const maxSpec = Math.max(1e-5, ...nonModSpecs);

  const handleProbe = async (e: React.FormEvent) => {
    e.preventDefault();
    const txt = probeText.trim();
    if (!txt) return;
    await onInteract(txt, 0, false);
  };

  const causalLinks = state.causalLinks ?? [];
  const recalledCausal = state.recalledCausal ?? [];
  const wmSlots = state.workingMemory ?? [];

  return (
    <div className="space-y-6">
      <div className="grid grid-cols-1 gap-6 lg:grid-cols-12">
        {/* Learned Symbols Table */}
        <section className="rounded-lg border border-slate-200 bg-white p-5 lg:col-span-7">
          <div className="flex flex-wrap items-center justify-between gap-2">
            <div>
              <h2 className="text-sm font-semibold text-slate-900">
                Cross-Situational Symbol Specificity & Operators (Zero Wordlists)
              </h2>
              <p className="mt-0.5 text-xs text-slate-500">
                Dual-stream semantic subspace separates invariant referents, filters background fillers, and discovers negation operators via valence conflict.
              </p>
            </div>
            <span className="font-mono text-xs tabular-nums text-slate-500">
              {state.learnedSymbols.length} bound units
            </span>
          </div>

          {state.learnedSymbols.length === 0 ? (
            <div className="mt-4 rounded border border-slate-200 bg-slate-50 p-6 text-center text-xs text-slate-500">
              No human symbols bound yet. Speak to the agent in Live Umwelt or run the Lab Protocol teaching batches to observe specificity and negation emergence.
            </div>
          ) : (
            <div className="mt-4 max-h-[420px] overflow-y-auto">
              <table className="w-full text-left text-xs">
                <thead className="sticky top-0 bg-white">
                  <tr className="border-b border-slate-200 text-slate-500">
                    <th className="py-2 font-medium">Symbol</th>
                    <th className="py-2 font-medium">Specificity ||Δsem||</th>
                    <th className="py-2 text-right font-medium">Valence</th>
                    <th className="py-2 text-right font-medium">Uses</th>
                    <th className="py-2 text-right font-medium">Role</th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100 font-mono tabular-nums">
                  {state.learnedSymbols.map((sym) => {
                    const isOp = Boolean(sym.isModifier);
                    const ratio = isOp ? sym.modStrength ?? 1 : sym.specificity / maxSpec;
                    const active = state.learnedSymbols.length < 3 || ratio >= 0.42;
                    const val = sym.valence ?? 0;
                    const role = sym.emergentRole ?? (isOp ? "OP" : active ? "OBJ" : "BND");
                    return (
                      <tr key={sym.text} className="text-slate-700">
                        <td className="py-2 pr-3 font-semibold text-slate-900">{sym.text}</td>
                        <td className="py-2 pr-3">
                          <div className="flex items-center gap-2.5">
                            <div className="h-2 w-24 overflow-hidden rounded-sm bg-slate-100">
                              <div
                                className={`h-full ${
                                  isOp ? "bg-amber-600" : active ? "bg-cyan-600" : "bg-slate-400"
                                }`}
                                style={{ width: `${Math.min(100, ratio * 100)}%` }}
                              />
                            </div>
                            <span>
                              {isOp
                                ? `mod ${(sym.modStrength ?? 0).toFixed(2)}`
                                : sym.specificity.toFixed(3)}
                            </span>
                          </div>
                        </td>
                        <td
                          className={`py-2 text-right ${
                            val > 0.2 ? "text-cyan-700" : val < -0.2 ? "text-rose-700" : "text-slate-500"
                          }`}
                        >
                          {val >= 0 ? `+${val.toFixed(2)}` : val.toFixed(2)}
                        </td>
                        <td className="py-2 text-right">{sym.usage.toFixed(0)}</td>
                        <td className="py-2 text-right">
                          <span
                            className={
                              role === "OP"
                                ? "font-semibold text-amber-700"
                                : role === "LOC"
                                ? "font-semibold text-indigo-700"
                                : role === "OBJ"
                                ? "text-cyan-700"
                                : "text-slate-400"
                            }
                          >
                            {role}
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

        {/* Top-Down Motor Steering & Causal Spreading Probe */}
        <section className="flex flex-col justify-between rounded-lg border border-slate-200 bg-white p-5 lg:col-span-5">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Top-Down Linguistic & Causal Recall Probe
            </h2>
            <p className="mt-0.5 text-xs text-slate-500">
              Inject phrases like “makanan kiri”, “bukan makanan”, or “lapar” without updating vocabulary weights to test PFC habit gating and causal spreading activation.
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
                placeholder="Probe (e.g. makanan kiri bahaya kanan, bukan bahaya kiri tapi makanan kanan)"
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

            <div className="mt-4 rounded border border-slate-200 bg-slate-50 p-3 text-xs space-y-1.5">
              <div className="flex justify-between text-slate-600">
                <span>Top-down priming window</span>
                <span className="font-mono tabular-nums text-slate-900">
                  {state.neuromodulators.topDownActiveTicks} ticks remaining
                </span>
              </div>
              <div className="flex justify-between text-slate-600">
                <span>Current emergent utterance</span>
                <span className="font-mono font-semibold text-slate-900">
                  {state.utterance || "—"}
                </span>
              </div>
              <div className="flex justify-between text-slate-600">
                <span>Recalled causal cues</span>
                <span className="font-mono text-cyan-700">
                  {recalledCausal.length > 0 ? recalledCausal.join(" · ") : "none active"}
                </span>
              </div>
            </div>

            {wmSlots.length > 0 && (
              <div className="mt-5">
                <h3 className="text-xs font-semibold text-slate-800">
                  7-Slot Theta-Gamma PBWM Working Memory (FHRR Bound Clauses)
                </h3>
                <div className="mt-2 divide-y divide-slate-100 rounded border border-slate-200 font-mono text-xs tabular-nums">
                  {wmSlots.map((slot) => (
                    <div
                      key={slot.slot}
                      className={`flex items-center justify-between px-3 py-1.5 ${
                        slot.locked ? "bg-cyan-50/60" : "bg-white"
                      }`}
                    >
                      <span className="truncate pr-2 text-slate-800">
                        γ[{slot.slot}] {slot.summary || "empty"}
                      </span>
                      <span className="shrink-0 text-slate-500">
                        {slot.salience > 0.01
                          ? `sal ${slot.salience.toFixed(2)} · val ${slot.valence >= 0 ? "+" : ""}${slot.valence.toFixed(2)}${slot.locked ? " · LOCK" : ""}`
                          : "open"}
                      </span>
                    </div>
                  ))}
                </div>
              </div>
            )}

            <div className="mt-5">
              <h3 className="text-xs font-semibold text-slate-800">
                Embodied Causal Graph (Pre-Reward Eligibility)
              </h3>
              {causalLinks.length === 0 ? (
                <p className="mt-2 text-xs text-slate-500">
                  No directed causal links consolidated yet. Once the agent transitions from hunger or sensory cues into nutrient reward, causal edges emerge automatically.
                </p>
              ) : (
                <div className="mt-2 max-h-36 overflow-y-auto divide-y divide-slate-100 border border-slate-200 rounded">
                  {causalLinks.slice(0, 10).map((edge) => (
                    <div
                      key={`${edge.from}-${edge.to}`}
                      className="flex items-center justify-between px-3 py-1.5 font-mono text-xs tabular-nums"
                    >
                      <span className="text-slate-800">
                        {edge.from} → {edge.to}
                      </span>
                      <span className="text-cyan-700">w={edge.weight.toFixed(3)}</span>
                    </div>
                  ))}
                </div>
              )}
            </div>

            <div className="mt-5">
              <h3 className="text-xs font-semibold text-slate-800">Recent Speech Exchanges</h3>
              {events.length === 0 ? (
                <p className="mt-2 text-xs text-slate-500">No caregiver exchanges recorded in this session yet.</p>
              ) : (
                <div className="mt-2 space-y-2 max-h-48 overflow-y-auto">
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
