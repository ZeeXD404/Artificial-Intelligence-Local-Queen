import { useCallback, useEffect, useRef, useState } from "react";
import { CorticalFieldView } from "./components/CorticalFieldView";
import { LabProtocolView } from "./components/LabProtocolView";
import { ReasoningLabView } from "./components/ReasoningLabView";
import { SymbolGroundingView } from "./components/SymbolGroundingView";
import { UmweltView } from "./components/UmweltView";
import type {
  BrainState,
  CaregiverEvent,
  InteractResponse,
  SwrSleepResponse,
  WorkspaceTab,
} from "./types";

const NAV_TABS: Array<{ id: WorkspaceTab; label: string }> = [
  { id: "umwelt", label: "Live Umwelt" },
  { id: "cortex", label: "Cortical Field" },
  { id: "symbols", label: "Symbol Grounding" },
  { id: "reasoning", label: "Reasoning & Memory" },
  { id: "protocol", label: "Lab Protocol" },
];

export function App() {
  const [tab, setTab] = useState<WorkspaceTab>("umwelt");
  const [state, setState] = useState<BrainState | null>(null);
  const [events, setEvents] = useState<CaregiverEvent[]>([]);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const inFlightRef = useRef(false);

  const fetchState = useCallback(async () => {
    if (inFlightRef.current) return;
    inFlightRef.current = true;
    try {
      const res = await fetch("/api/brain/state");
      const data = (await res.json()) as BrainState;
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Failed to read cortical brain state");
      }
      setState(data);
      setError(null);
    } catch (err) {
      setError(err instanceof Error ? err.message : "Failed to reach local engine");
    } finally {
      inFlightRef.current = false;
    }
  }, []);

  useEffect(() => {
    void fetchState();
    const timer = window.setInterval(() => {
      if (document.visibilityState === "visible") {
        void fetchState();
      }
    }, 120);
    return () => window.clearInterval(timer);
  }, [fetchState]);

  const handleWorldAction = async (payload: Record<string, unknown>) => {
    setBusy(true);
    setError(null);
    try {
      const res = await fetch("/api/brain/world", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(payload),
      });
      const data = (await res.json()) as BrainState | SwrSleepResponse;
      if (!res.ok || !data.ok) {
        throw new Error((data as { error?: string }).error || "World action failed");
      }
      if ("agent" in data) {
        setState(data);
      } else {
        await fetchState();
      }
      return data;
    } catch (err) {
      setError(err instanceof Error ? err.message : "World action failed");
      return null;
    } finally {
      setBusy(false);
    }
  };

  const handleInteract = async (
    text: string,
    rewardSignal: number,
    bindWords: boolean
  ) => {
    setBusy(true);
    setError(null);
    try {
      const res = await fetch("/api/brain/interact", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ text, rewardSignal, bindWords }),
      });
      const data = (await res.json()) as InteractResponse;
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Interaction failed");
      }
      setEvents((prev) => [
        {
          id: `${Date.now()}-${Math.random().toString(36).slice(2, 7)}`,
          input: data.input,
          rewardSignal,
          bindWords,
          utterance: data.utterance,
          isGroundedLanguage: data.isGroundedLanguage,
          knownWordHits: data.knownWordHits,
          boundCount: data.boundCount,
          prevAction: data.prevAction,
          shiftedAction: data.shiftedAction,
          ticksLived: data.ticksLived,
        },
        ...prev.slice(0, 39),
      ]);
      await fetchState();
    } catch (err) {
      setError(err instanceof Error ? err.message : "Interaction failed");
    } finally {
      setBusy(false);
    }
  };

  return (
    <div className="min-h-screen bg-slate-50 text-slate-900">
      {/* Strict 3-Zone Top Bar */}
      <header className="sticky top-0 z-20 border-b border-slate-200 bg-white">
        <div className="mx-auto flex h-14 max-w-[1400px] items-center justify-between gap-8 px-4 sm:px-6">
          {/* Zone 1: Single-line Wordmark */}
          <a
            href="#top"
            onClick={(e) => {
              e.preventDefault();
              setTab("umwelt");
            }}
            className="text-base font-bold tracking-tight text-slate-900 whitespace-nowrap shrink-0"
          >
            SplitBrain Edge AI
          </a>

          {/* Zone 2: 4 Clean Single-Line Nav Links */}
          <nav className="flex items-center gap-6 overflow-x-auto text-sm font-medium text-slate-600">
            {NAV_TABS.map((item) => {
              const selected = tab === item.id;
              return (
                <button
                  key={item.id}
                  type="button"
                  onClick={() => setTab(item.id)}
                  className={`border-b-2 py-4 transition-colors whitespace-nowrap shrink-0 ${
                    selected
                      ? "border-cyan-600 text-slate-900"
                      : "border-transparent hover:text-slate-900"
                  }`}
                >
                  {item.label}
                </button>
              );
            })}
          </nav>

          {/* Zone 3: Single Primary Action */}
          <div className="shrink-0">
            <button
              type="button"
              disabled={busy}
              onClick={() => void handleWorldAction({ action: "trigger_swr_sleep", bursts: 200 })}
              className="rounded-md bg-slate-900 px-4 py-2 text-xs font-medium text-white whitespace-nowrap shrink-0 hover:bg-slate-800 disabled:opacity-50"
            >
              SWR Sleep Burst
            </button>
          </div>
        </div>
      </header>

      <main className="mx-auto max-w-[1400px] px-4 py-5 sm:px-6">
        {/* Precision Telemetry Ribbon */}
        <div className="mb-5 flex flex-wrap items-center justify-between gap-x-6 gap-y-2 border-b border-slate-200 pb-3 text-xs">
          <div className="flex flex-wrap items-center gap-x-4 gap-y-1">
            {state ? (
              <>
                <span
                  className={`font-medium ${
                    state.paused ? "text-amber-700" : "text-emerald-700"
                  }`}
                >
                  {state.paused ? "■ Paused" : "● Live 25 Hz"}
                </span>
                {state.agent.invertedPhysics && (
                  <span className="font-medium text-amber-700">
                    ▲ Physics Inverted
                  </span>
                )}
                {state.agent.visionOccluded && (
                  <span className="font-medium text-slate-700">
                    ● Vision Occluded
                  </span>
                )}
                <span className="text-slate-400" aria-hidden="true">
                  ·
                </span>
                <span className="font-mono tabular-nums text-slate-700">
                  t={state.ticksLived} ticks
                </span>
                <span className="text-slate-400" aria-hidden="true">
                  ·
                </span>
                <span className="font-mono tabular-nums text-slate-700">
                  SWR {state.swrReplaysTotal}
                </span>
                <span className="text-slate-400" aria-hidden="true">
                  ·
                </span>
                <span className="font-mono tabular-nums text-slate-700">
                  Hippocampus {state.hippocampusCount} ep
                </span>
              </>
            ) : (
              <span className="text-slate-500">Connecting to cortical daemon...</span>
            )}
          </div>

          {state && (
            <div className="flex flex-wrap items-center gap-x-4 gap-y-1 font-mono tabular-nums text-slate-700">
              <span>E {(state.agent.energy * 100).toFixed(1)}%</span>
              <span>H {(state.agent.integrity * 100).toFixed(1)}%</span>
              <span>MSE {state.neuromodulators.predMse.toFixed(4)}</span>
              <span>DA {state.neuromodulators.da.toFixed(2)}</span>
              <span>NE {state.neuromodulators.ne.toFixed(2)}</span>
              <span>ACh {state.neuromodulators.ach.toFixed(2)}</span>
            </div>
          )}
        </div>

        {error && (
          <div className="mb-5 rounded-md border border-rose-200 bg-rose-50 px-4 py-2.5 text-xs text-rose-800">
            ✖ {error}
          </div>
        )}

        {!state ? (
          <div className="flex h-72 items-center justify-center rounded-lg border border-slate-200 bg-white text-sm text-slate-500">
            Initializing continuous 25 Hz cortical daemon...
          </div>
        ) : (
          <>
            {tab === "umwelt" && (
              <UmweltView
                state={state}
                busy={busy}
                events={events}
                onWorldAction={handleWorldAction}
                onInteract={handleInteract}
              />
            )}
            {tab === "cortex" && <CorticalFieldView state={state} />}
            {tab === "symbols" && (
              <SymbolGroundingView
                state={state}
                busy={busy}
                events={events}
                onInteract={handleInteract}
              />
            )}
            {tab === "reasoning" && (
              <ReasoningLabView state={state} onRefresh={fetchState} />
            )}
            {tab === "protocol" && (
              <LabProtocolView
                state={state}
                busy={busy}
                onWorldAction={handleWorldAction}
                onInteract={handleInteract}
              />
            )}
          </>
        )}
      </main>
    </div>
  );
}

export default App;
