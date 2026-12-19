import { useState } from "react";
import { Play } from "lucide-react";
import type { BrainState } from "../types";

interface LabProtocolViewProps {
  state: BrainState;
  busy: boolean;
  onWorldAction: (payload: Record<string, unknown>) => Promise<unknown>;
  onInteract: (text: string, rewardSignal: number, bindWords: boolean) => Promise<void>;
}

export function LabProtocolView({
  state,
  busy,
  onWorldAction,
  onInteract,
}: LabProtocolViewProps) {
  const [runningBatch, setRunningBatch] = useState<string | null>(null);
  const [lastReport, setLastReport] = useState<string | null>(null);

  const runForagingTrial = async () => {
    setRunningBatch("foraging");
    setLastReport(null);
    const startTicks = state.ticksLived;
    const startGood = state.agent.goodEaten;
    const startBad = state.agent.badHit;
    await onWorldAction({ action: "step_ticks", ticks: 2000 });
    setRunningBatch(null);
    setLastReport(
      `Executed +2000 live online ticks from tick ${startTicks} (starting counts: ${startGood} food, ${startBad} hazard). Switch to Live Umwelt to inspect current totals and MSE curve.`
    );
  };

  const runNoisyGroundingBatch = async () => {
    setRunningBatch("grounding");
    setLastReport(null);
    // Pause background thread briefly during controlled co-occurrence teaching
    const wasPaused = state.paused;
    await onWorldAction({ action: "set_paused", paused: true });

    const ax = state.agent.x;
    const ay = state.agent.y;
    const th = state.agent.theta;
    const pt = (angOff: number, dist: number) => ({
      x: Math.max(-0.9, Math.min(0.9, ax + Math.cos(th + angOff) * dist)),
      y: Math.max(-0.9, Math.min(0.9, ay + Math.sin(th + angOff) * dist)),
    });
    const fPt = pt(0, 0.24);
    const lPt = pt(Math.PI / 2, 0.28);
    const rPt = pt(-Math.PI / 2, 0.28);

    const episodes = [
      { kind: "spawn_food", x: fPt.x, y: fPt.y, phrase: "ada makanan depan", reward: 0.75 },
      { kind: "spawn_food", x: lPt.x, y: lPt.y, phrase: "ini makanan sebelah kiri", reward: 0.75 },
      { kind: "spawn_food", x: rPt.x, y: rPt.y, phrase: "ini makanan sebelah kanan", reward: 0.75 },
      { kind: "spawn_hazard", x: fPt.x, y: fPt.y, phrase: "awas bukan makanan tapi bahaya", reward: -0.78 },
      { kind: "spawn_shelter", x: ax, y: ay, phrase: "bukan bahaya tapi aman", reward: 0.45 },
      { kind: "spawn_shelter", x: ax, y: ay, phrase: "sekarang kamu aman", reward: 0.45 },
    ] as const;

    for (let round = 0; round < 5; round++) {
      for (const ep of episodes) {
        await onWorldAction({ action: ep.kind, x: ep.x, y: ep.y, isolate: true });
        await onInteract(ep.phrase, ep.reward, true);
      }
    }

    if (!wasPaused) {
      await onWorldAction({ action: "set_paused", paused: false });
    }
    setRunningBatch(null);
    setLastReport(
      "Completed 30 noisy cross-situational caregiver exchanges across directional food, shelter, boundary, and negation contrast contexts. Open Symbol Grounding to inspect emergent roles (OP/LOC/OBJ/BND), PBWM working memory slots, and compositional steering probes."
    );
  };

  const runPhysicsInversion = async () => {
    setRunningBatch("inversion");
    setLastReport(null);
    await onWorldAction({ action: "toggle_invert_physics" });
    await onWorldAction({ action: "step_ticks", ticks: 800 });
    setRunningBatch(null);
    setLastReport(
      "Toggled Alpha/Beta physics polarity and ran +800 adaptation ticks to let predictive coding and striatal traces re-learn inverted contingencies."
    );
  };

  const runSwrConsolidation = async () => {
    setRunningBatch("swr");
    setLastReport(null);
    await onWorldAction({ action: "trigger_swr_sleep", bursts: 300 });
    setRunningBatch(null);
    setLastReport("Executed 300 prioritized hippocampal Sharp-Wave Ripple (SWR) replay bursts.");
  };

  const activeBusy = busy || runningBatch !== null;

  return (
    <div className="space-y-6">
      {lastReport && (
        <div className="rounded-lg border border-cyan-200 bg-cyan-50/70 px-4 py-3 text-xs text-slate-800">
          {lastReport}
        </div>
      )}

      <div className="grid grid-cols-1 gap-6 md:grid-cols-2">
        <section className="flex flex-col justify-between rounded-lg border border-slate-200 bg-white p-5">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              01. Online Survival & Predictive Coding Convergence
            </h2>
            <p className="mt-1.5 text-xs leading-relaxed text-slate-600">
              Advances the real-time cortical brain by 2,000 embodied physics ticks using local predictive coding inference, action-conditioned corollary discharge matrices, and three-factor TD eligibility traces.
            </p>
          </div>
          <div className="mt-4 flex items-center justify-between border-t border-slate-200 pt-3">
            <span className="font-mono text-xs tabular-nums text-slate-500">
              current MSE: {state.neuromodulators.predMse.toFixed(4)}
            </span>
            <button
              type="button"
              disabled={activeBusy}
              onClick={() => void runForagingTrial()}
              className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-3.5 py-2 text-xs font-medium text-white whitespace-nowrap hover:bg-slate-800 disabled:opacity-50"
            >
              <Play className="h-3.5 w-3.5" />
              {runningBatch === "foraging" ? "Running..." : "Run +2000 Ticks"}
            </button>
          </div>
        </section>

        <section className="flex flex-col justify-between rounded-lg border border-slate-200 bg-white p-5">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              02. Non-Stationary Physics Inversion
            </h2>
            <p className="mt-1.5 text-xs leading-relaxed text-slate-600">
              Flips Alpha and Beta valence in the world physics and runs 800 online ticks so surprise (NE) rises and striatal D1/D2 policies invert without resetting weights.
            </p>
          </div>
          <div className="mt-4 flex items-center justify-between border-t border-slate-200 pt-3">
            <span className="font-mono text-xs tabular-nums text-slate-500">
              mode: {state.agent.invertedPhysics ? "Inverted" : "Standard"}
            </span>
            <button
              type="button"
              disabled={activeBusy}
              onClick={() => void runPhysicsInversion()}
              className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-3.5 py-2 text-xs font-medium text-white whitespace-nowrap hover:bg-slate-800 disabled:opacity-50"
            >
              <Play className="h-3.5 w-3.5" />
              {runningBatch === "inversion" ? "Adapting..." : "Invert & Adapt"}
            </button>
          </div>
        </section>

        <section className="flex flex-col justify-between rounded-lg border border-slate-200 bg-white p-5">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              03. Zero-Stopword Cross-Situational Teaching
            </h2>
            <p className="mt-1.5 text-xs leading-relaxed text-slate-600">
              Co-occurs multi-word phrases containing common filler tokens across distinct physical stimuli to demonstrate automatic specificity collapse without any hardcoded stopword list.
            </p>
          </div>
          <div className="mt-4 flex items-center justify-between border-t border-slate-200 pt-3">
            <span className="font-mono text-xs tabular-nums text-slate-500">
              bound symbols: {state.learnedSymbols.length}
            </span>
            <button
              type="button"
              disabled={activeBusy}
              onClick={() => void runNoisyGroundingBatch()}
              className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-3.5 py-2 text-xs font-medium text-white whitespace-nowrap hover:bg-slate-800 disabled:opacity-50"
            >
              <Play className="h-3.5 w-3.5" />
              {runningBatch === "grounding" ? "Teaching..." : "Run Teaching Batch"}
            </button>
          </div>
        </section>

        <section className="flex flex-col justify-between rounded-lg border border-slate-200 bg-white p-5">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              04. Hippocampal SWR Replay Consolidation
            </h2>
            <p className="mt-1.5 text-xs leading-relaxed text-slate-600">
              Replays high-salience episodic transitions from the hippocampal ring buffer through the world model and basal ganglia critic to consolidate survival knowledge offline.
            </p>
          </div>
          <div className="mt-4 flex items-center justify-between border-t border-slate-200 pt-3">
            <span className="font-mono text-xs tabular-nums text-slate-500">
              buffer: {state.hippocampusCount} · total: {state.swrReplaysTotal}
            </span>
            <button
              type="button"
              disabled={activeBusy}
              onClick={() => void runSwrConsolidation()}
              className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-3.5 py-2 text-xs font-medium text-white whitespace-nowrap hover:bg-slate-800 disabled:opacity-50"
            >
              <Play className="h-3.5 w-3.5" />
              {runningBatch === "swr" ? "Replaying..." : "Run +300 SWR"}
            </button>
          </div>
        </section>
      </div>
    </div>
  );
}
