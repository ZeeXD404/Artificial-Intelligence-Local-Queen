import { useCallback, useEffect, useRef, useState } from "react";
import { Eye, EyeOff, Pause, Play, RotateCcw, Send, Shuffle, SkipForward } from "lucide-react";
import type { BrainState, CaregiverEvent, SpawnKind, TraceSample } from "../types";

interface UmweltViewProps {
  state: BrainState;
  busy: boolean;
  events: CaregiverEvent[];
  onWorldAction: (payload: Record<string, unknown>) => Promise<unknown>;
  onInteract: (text: string, rewardSignal: number, bindWords: boolean) => Promise<void>;
}

const ACTION_LABELS: Record<string, string> = {
  FWD: "Forward Burst",
  VEER_L: "Veer Left",
  VEER_R: "Veer Right",
  TURN_L: "Sharp Turn Left",
  TURN_R: "Sharp Turn Right",
  BRAKE: "Brake / Reverse",
};

export function UmweltView({
  state,
  busy,
  events,
  onWorldAction,
  onInteract,
}: UmweltViewProps) {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const [spawnKind, setSpawnKind] = useState<SpawnKind>("spawn_food");
  const [cursorCoords, setCursorCoords] = useState<{ x: number; y: number } | null>(null);
  const [speechText, setSpeechText] = useState("");
  const [rewardSignal, setRewardSignal] = useState<number>(0);
  const [bindWords, setBindWords] = useState<boolean>(true);
  const [hoveredTrace, setHoveredTrace] = useState<TraceSample | null>(null);

  const drawCanvas = useCallback(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const rect = canvas.getBoundingClientRect();
    if (rect.width < 10 || rect.height < 10) return;

    const w = Math.round(rect.width * dpr);
    const h = Math.round(rect.height * dpr);
    if (canvas.width !== w || canvas.height !== h) {
      canvas.width = w;
      canvas.height = h;
    }

    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    ctx.save();
    ctx.scale(dpr, dpr);
    const cw = rect.width;
    const ch = rect.height;
    const size = Math.min(cw, ch) - 36;
    const ox = (cw - size) * 0.5;
    const oy = (ch - size) * 0.5;

    const toPx = (wx: number, wy: number) => ({
      px: ox + ((wx + 1) * 0.5) * size,
      py: oy + ((1 - wy) * 0.5) * size,
    });

    // Clinical Lab Background
    ctx.fillStyle = "#f8fafc";
    ctx.fillRect(0, 0, cw, ch);

    // Arena field
    ctx.fillStyle = "#ffffff";
    ctx.fillRect(ox, oy, size, size);

    // Precision grid (0.25 unit ticks)
    ctx.strokeStyle = "#e2e8f0";
    ctx.lineWidth = 1;
    for (let g = 0; g <= 8; g++) {
      const t = g / 8;
      const gx = ox + t * size;
      const gy = oy + t * size;
      ctx.beginPath();
      ctx.moveTo(gx, oy);
      ctx.lineTo(gx, oy + size);
      ctx.stroke();
      ctx.beginPath();
      ctx.moveTo(ox, gy);
      ctx.lineTo(ox + size, gy);
      ctx.stroke();
    }

    // Center axes
    ctx.strokeStyle = "#cbd5e1";
    ctx.beginPath();
    ctx.moveTo(ox + size * 0.5, oy);
    ctx.lineTo(ox + size * 0.5, oy + size);
    ctx.moveTo(ox, oy + size * 0.5);
    ctx.lineTo(ox + size, oy + size * 0.5);
    ctx.stroke();

    // Arena hairline border
    ctx.strokeStyle = "#94a3b8";
    ctx.lineWidth = 1.25;
    ctx.strokeRect(ox, oy, size, size);

    const { agent, entities, sensors, imaginedPath } = state;
    const ap = toPx(agent.x, agent.y);

    // 8 Sensory Ray Cones (dimmed when visual modality is occluded)
    const raySpan = Math.PI / 8;
    const maxRayPx = (1.45 / 2.0) * size * 0.52;
    for (let r = 0; r < 8; r++) {
      const ang = agent.theta + (2 * Math.PI * r) / 8;
      const ba = sensors[r * 4 + 0] ?? 0;
      const bb = sensors[r * 4 + 1] ?? 0;
      const bg = sensors[r * 4 + 2] ?? 0;
      const wp = sensors[r * 4 + 3] ?? 0;
      const intensity = Math.max(ba, bb, bg, wp * 0.5);

      let stroke = agent.visionOccluded ? "rgba(148, 163, 184, 0.14)" : "rgba(148, 163, 184, 0.25)";
      let fill = agent.visionOccluded ? "rgba(15, 23, 42, 0.02)" : "rgba(148, 163, 184, 0.04)";
      const isAlphaFood = !agent.invertedPhysics;
      if (!agent.visionOccluded) {
        if (ba >= bb && ba >= bg && ba > 0.08) {
          stroke = isAlphaFood ? "rgba(8, 145, 178, 0.45)" : "rgba(225, 29, 72, 0.45)";
          fill = isAlphaFood ? "rgba(8, 145, 178, 0.12)" : "rgba(225, 29, 72, 0.12)";
        } else if (bb >= ba && bb >= bg && bb > 0.08) {
          stroke = isAlphaFood ? "rgba(225, 29, 72, 0.45)" : "rgba(8, 145, 178, 0.45)";
          fill = isAlphaFood ? "rgba(225, 29, 72, 0.12)" : "rgba(8, 145, 178, 0.12)";
        } else if (bg > 0.08) {
          stroke = "rgba(37, 99, 235, 0.4)";
          fill = "rgba(37, 99, 235, 0.10)";
        }
      }

      const len = maxRayPx * (0.45 + 0.55 * Math.min(1, intensity));
      ctx.beginPath();
      ctx.moveTo(ap.px, ap.py);
      ctx.arc(ap.px, ap.py, len, -ang - raySpan * 0.65, -ang + raySpan * 0.65);
      ctx.closePath();
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.strokeStyle = stroke;
      ctx.lineWidth = 1;
      ctx.stroke();
    }

    // Entities (0 = Alpha, 1 = Beta, 2 = Shelter)
    for (const ent of entities) {
      const ep = toPx(ent.x, ent.y);
      const radPx = Math.max(5, ent.radius * size * 0.5);

      if (ent.kind === 2) {
        // Gamma Shelter: blue calibrated square outline + soft fill
        ctx.fillStyle = "rgba(37, 99, 235, 0.12)";
        ctx.strokeStyle = "#2563eb";
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.rect(ep.px - radPx, ep.py - radPx, radPx * 2, radPx * 2);
        ctx.fill();
        ctx.stroke();
      } else {
        const isNutrient =
          (!agent.invertedPhysics && ent.kind === 0) ||
          (agent.invertedPhysics && ent.kind === 1);
        ctx.fillStyle = isNutrient ? "#0891b2" : "#e11d48";
        ctx.strokeStyle = isNutrient ? "#164e63" : "#881337";
        ctx.lineWidth = 1.25;
        ctx.beginPath();
        if (ent.kind === 0) {
          ctx.arc(ep.px, ep.py, radPx * 0.65, 0, Math.PI * 2);
        } else {
          // Beta diamond shape so identity is clear regardless of color!
          const d = radPx * 0.78;
          ctx.moveTo(ep.px, ep.py - d);
          ctx.lineTo(ep.px + d, ep.py);
          ctx.lineTo(ep.px, ep.py + d);
          ctx.lineTo(ep.px - d, ep.py);
          ctx.closePath();
        }
        ctx.fill();
        ctx.stroke();
      }
    }

    // Imagined Active Inference 4-Step Trajectory
    if (imaginedPath.length > 1) {
      ctx.save();
      ctx.setLineDash([4, 3]);
      ctx.strokeStyle = "#0f172a";
      ctx.lineWidth = 1.75;
      ctx.beginPath();
      imaginedPath.forEach((pt, idx) => {
        const p = toPx(pt.x, pt.y);
        if (idx === 0) ctx.moveTo(p.px, p.py);
        else ctx.lineTo(p.px, p.py);
      });
      ctx.stroke();
      ctx.restore();

      const lastPt = imaginedPath[imaginedPath.length - 1];
      const lp = toPx(lastPt.x, lastPt.y);
      ctx.fillStyle = "#0f172a";
      ctx.beginPath();
      ctx.arc(lp.px, lp.py, 3, 0, Math.PI * 2);
      ctx.fill();
    }

    // Agent Body & Heading Arrow
    const agentRadius = Math.max(7, 0.048 * size * 0.5);
    ctx.save();
    ctx.translate(ap.px, ap.py);
    ctx.rotate(-agent.theta);

    ctx.fillStyle = "#0f172a";
    ctx.strokeStyle = "#ffffff";
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    ctx.arc(0, 0, agentRadius, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();

    // Forward nose pointer
    ctx.fillStyle = "#06b6d4";
    ctx.beginPath();
    ctx.moveTo(agentRadius + 5, 0);
    ctx.lineTo(agentRadius - 3, -4);
    ctx.lineTo(agentRadius - 3, 4);
    ctx.closePath();
    ctx.fill();
    ctx.restore();

    ctx.restore();
  }, [state]);

  useEffect(() => {
    drawCanvas();
  }, [drawCanvas]);

  const toWorldCoords = (clientX: number, clientY: number) => {
    const canvas = canvasRef.current;
    if (!canvas) return null;
    const rect = canvas.getBoundingClientRect();
    const size = Math.min(rect.width, rect.height) - 36;
    const ox = (rect.width - size) * 0.5;
    const oy = (rect.height - size) * 0.5;
    const wx = ((clientX - rect.left - ox) / size) * 2 - 1;
    const wy = 1 - ((clientY - rect.top - oy) / size) * 2;
    if (wx < -1 || wx > 1 || wy < -1 || wy > 1) return null;
    return {
      x: Math.max(-0.92, Math.min(0.92, wx)),
      y: Math.max(-0.92, Math.min(0.92, wy)),
    };
  };

  const handleCanvasClick = (e: React.MouseEvent<HTMLCanvasElement>) => {
    const coords = toWorldCoords(e.clientX, e.clientY);
    if (!coords) return;
    void onWorldAction({ action: spawnKind, x: coords.x, y: coords.y });
  };

  const handleSpeechSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!speechText.trim() && Math.abs(rewardSignal) < 0.01) return;
    const txt = speechText.trim();
    setSpeechText("");
    await onInteract(txt, rewardSignal, bindWords);
  };

  // Dual-Line SVG Chart geometry (Pred MSE & Homeostatic Wellbeing)
  const trace = state.trace;
  const chartW = 620;
  const chartH = 160;
  const padL = 44;
  const padR = 16;
  const padT = 14;
  const padB = 26;
  const plotW = chartW - padL - padR;
  const plotH = chartH - padT - padB;
  const maxMse = Math.max(0.02, ...trace.map((t) => t.predMse));

  const wellPath = trace
    .map((t, idx) => {
      const x = padL + (trace.length > 1 ? (idx / (trace.length - 1)) * plotW : plotW * 0.5);
      const well = 0.62 * t.energy + 0.38 * t.integrity;
      const y = padT + (1 - Math.max(0, Math.min(1, well))) * plotH;
      return `${idx === 0 ? "M" : "L"}${x.toFixed(1)},${y.toFixed(1)}`;
    })
    .join(" ");

  const msePath = trace
    .map((t, idx) => {
      const x = padL + (trace.length > 1 ? (idx / (trace.length - 1)) * plotW : plotW * 0.5);
      const normMse = Math.max(0, Math.min(1, t.predMse / maxMse));
      const y = padT + (1 - normMse) * plotH;
      return `${idx === 0 ? "M" : "L"}${x.toFixed(1)},${y.toFixed(1)}`;
    })
    .join(" ");

  const latestEvent = events[0] ?? null;

  return (
    <div className="space-y-6">
      {/* Asymmetric Split Console */}
      <div className="flex flex-col gap-6 lg:flex-row lg:items-stretch">
        {/* Left Control & Caregiver Column */}
        <div className="flex w-full shrink-0 flex-col gap-5 lg:w-[370px]">
          {/* Umwelt & Simulation Controls */}
          <section className="rounded-lg border border-slate-200 bg-white p-4">
            <div className="flex items-center justify-between">
              <h2 className="text-sm font-semibold text-slate-900">Umwelt Controls</h2>
              <span className="font-mono text-xs tabular-nums text-slate-500">
                {state.agent.goodEaten} food · {state.agent.badHit} hazard · {state.agent.wallHits} wall
              </span>
            </div>

            <div className="mt-3">
              <div className="text-xs font-medium text-slate-600">Canvas Click Placement</div>
              <div className="mt-1.5 grid grid-cols-3 gap-1 rounded-md bg-slate-100 p-1">
                {(
                  [
                    { id: "spawn_food", label: "Alpha" },
                    { id: "spawn_hazard", label: "Beta" },
                    { id: "spawn_shelter", label: "Shelter" },
                  ] as const
                ).map((item) => (
                  <button
                    key={item.id}
                    type="button"
                    onClick={() => setSpawnKind(item.id)}
                    className={`rounded px-2.5 py-1.5 text-xs font-medium whitespace-nowrap transition-colors ${
                      spawnKind === item.id
                        ? "bg-white text-slate-900 shadow-sm"
                        : "text-slate-600 hover:text-slate-900"
                    }`}
                  >
                    {item.label}
                  </button>
                ))}
              </div>
            </div>

            <div className="mt-3 grid grid-cols-2 gap-2">
              <button
                type="button"
                disabled={busy}
                onClick={() => void onWorldAction({ action: "set_paused", paused: !state.paused })}
                className="inline-flex items-center justify-center gap-1.5 rounded-md border border-slate-200 bg-white px-3 py-2 text-xs font-medium text-slate-700 whitespace-nowrap hover:bg-slate-50 disabled:opacity-50"
              >
                {state.paused ? <Play className="h-3.5 w-3.5" /> : <Pause className="h-3.5 w-3.5" />}
                {state.paused ? "Resume 25 Hz" : "Pause Loop"}
              </button>

              <button
                type="button"
                disabled={busy}
                onClick={() => void onWorldAction({ action: "step_ticks", ticks: 500 })}
                className="inline-flex items-center justify-center gap-1.5 rounded-md border border-slate-200 bg-white px-3 py-2 text-xs font-medium text-slate-700 whitespace-nowrap hover:bg-slate-50 disabled:opacity-50"
              >
                <SkipForward className="h-3.5 w-3.5" />
                Step +500 Ticks
              </button>

              <button
                type="button"
                disabled={busy}
                onClick={() => void onWorldAction({ action: "toggle_invert_physics" })}
                className={`inline-flex items-center justify-center gap-1.5 rounded-md border px-3 py-2 text-xs font-medium whitespace-nowrap transition-colors disabled:opacity-50 ${
                  state.agent.invertedPhysics
                    ? "border-amber-300 bg-amber-50 text-amber-800"
                    : "border-slate-200 bg-white text-slate-700 hover:bg-slate-50"
                }`}
              >
                <Shuffle className="h-3.5 w-3.5" />
                {state.agent.invertedPhysics ? "Restore Physics" : "Invert Physics"}
              </button>

              <button
                type="button"
                disabled={busy}
                onClick={() => void onWorldAction({ action: "toggle_vision_occluded" })}
                className={`col-span-2 inline-flex items-center justify-center gap-1.5 rounded-md border px-3 py-2 text-xs font-medium whitespace-nowrap transition-colors disabled:opacity-50 ${
                  state.agent.visionOccluded
                    ? "border-slate-800 bg-slate-900 text-white"
                    : "border-slate-200 bg-white text-slate-700 hover:bg-slate-50"
                }`}
              >
                {state.agent.visionOccluded ? (
                  <Eye className="h-3.5 w-3.5" />
                ) : (
                  <EyeOff className="h-3.5 w-3.5" />
                )}
                {state.agent.visionOccluded
                  ? "Restore Vision Rays (Blind Mode Active)"
                  : "Occlude Vision (Test Olfaction + Acoustic)"}
              </button>

              <button
                type="button"
                disabled={busy}
                onClick={() => void onWorldAction({ action: "reset_tabula_rasa" })}
                className="col-span-2 inline-flex items-center justify-center gap-1.5 rounded-md border border-slate-200 bg-white px-3 py-2 text-xs font-medium text-rose-700 whitespace-nowrap hover:bg-rose-50 disabled:opacity-50"
              >
                <RotateCcw className="h-3.5 w-3.5" />
                Reset Newborn
              </button>
            </div>
          </section>

          {/* Caregiver Speech & Emergent Utterance */}
          <section className="flex flex-1 flex-col justify-between rounded-lg border border-slate-200 bg-white p-4">
            <div>
              <div className="flex items-center justify-between">
                <h2 className="text-sm font-semibold text-slate-900">Caregiver Interaction</h2>
                <span className="font-mono text-xs tabular-nums text-slate-500">
                  {state.learnedSymbols.length} symbols
                </span>
              </div>

              {/* Live Emergent Output */}
              <div className="mt-3 rounded-md border border-slate-200 bg-slate-50 p-3">
                <div className="flex items-center justify-between text-xs text-slate-500">
                  <span>
                    {state.isGroundedLanguage
                      ? "● Grounded Explaining-Away"
                      : "○ Pre-linguistic Pulse"}
                  </span>
                  <span className="font-mono tabular-nums">
                    {ACTION_LABELS[state.agent.chosenActionCode] ?? state.agent.chosenActionCode}
                  </span>
                </div>
                <div className="mt-1.5 font-mono text-base font-semibold text-slate-900">
                  {state.utterance || "—"}
                </div>
                {state.emittedTokens.length > 0 && (
                  <div className="mt-1.5 flex flex-wrap gap-x-3 gap-y-1 font-mono text-xs text-slate-600 tabular-nums">
                    {state.emittedTokens.map((tok) => (
                      <span key={tok.text}>
                        {tok.text} (cos {tok.cosine.toFixed(2)})
                      </span>
                    ))}
                  </div>
                )}
              </div>

              <form onSubmit={handleSpeechSubmit} className="mt-3 space-y-2.5">
                <div>
                  <label htmlFor="caregiver-speech" className="sr-only">
                    Caregiver speech input
                  </label>
                  <input
                    id="caregiver-speech"
                    type="text"
                    value={speechText}
                    onChange={(e) => setSpeechText(e.target.value)}
                    placeholder="Speak naturally (e.g. ada makanan di depan)"
                    className="w-full rounded-md border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 placeholder:text-slate-400 focus:border-cyan-600 focus:outline-none"
                  />
                </div>

                <div className="grid grid-cols-3 gap-1 rounded-md bg-slate-100 p-1">
                  {[
                    { v: 0, label: "Neutral" },
                    { v: 0.75, label: "+DA Praise" },
                    { v: -0.75, label: "-DA Warn" },
                  ].map((opt) => (
                    <button
                      key={opt.v}
                      type="button"
                      onClick={() => setRewardSignal(opt.v)}
                      className={`rounded px-2 py-1 text-xs font-medium whitespace-nowrap transition-colors ${
                        rewardSignal === opt.v
                          ? "bg-white text-slate-900 shadow-sm"
                          : "text-slate-600 hover:text-slate-900"
                      }`}
                    >
                      {opt.label}
                    </button>
                  ))}
                </div>

                <div className="flex items-center justify-between gap-2 pt-1">
                  <div className="flex items-center gap-1 rounded-md bg-slate-100 p-1">
                    <button
                      type="button"
                      onClick={() => setBindWords(true)}
                      className={`rounded px-2.5 py-1 text-xs font-medium whitespace-nowrap ${
                        bindWords ? "bg-white text-slate-900 shadow-sm" : "text-slate-600"
                      }`}
                    >
                      Bind Words
                    </button>
                    <button
                      type="button"
                      onClick={() => setBindWords(false)}
                      className={`rounded px-2.5 py-1 text-xs font-medium whitespace-nowrap ${
                        !bindWords ? "bg-white text-slate-900 shadow-sm" : "text-slate-600"
                      }`}
                    >
                      Probe Only
                    </button>
                  </div>

                  <button
                    type="submit"
                    disabled={busy}
                    className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-4 py-2 text-xs font-medium text-white whitespace-nowrap hover:bg-slate-800 disabled:opacity-50"
                  >
                    <Send className="h-3.5 w-3.5" />
                    Send Speech
                  </button>
                </div>
              </form>
            </div>

            {latestEvent && (
              <div className="mt-4 border-t border-slate-200 pt-3 text-xs text-slate-600">
                <div className="flex items-center justify-between">
                  <span className="font-medium text-slate-800">Latest Exchange</span>
                  <span className="font-mono tabular-nums text-slate-500">
                    tick {latestEvent.ticksLived} · {latestEvent.prevAction} → {latestEvent.shiftedAction}
                  </span>
                </div>
                <div className="mt-1 truncate text-slate-500">
                  Heard “{latestEvent.input || "(neuromodulation only)"}” ({latestEvent.knownWordHits} known, {latestEvent.boundCount} bound)
                </div>
              </div>
            )}
          </section>
        </div>

        {/* Main 2D Physics Umwelt Stage */}
        <section className="flex min-w-0 flex-1 flex-col rounded-lg border border-slate-200 bg-white p-4">
          <div className="flex flex-wrap items-center justify-between gap-3 border-b border-slate-200 pb-3">
            <div>
              <h2 className="text-sm font-semibold text-slate-900">
                Continuous 2D Physics Umwelt
              </h2>
              <p className="mt-0.5 text-xs text-slate-500">
                Click inside the coordinate field to inject{" "}
                {spawnKind === "spawn_food"
                  ? "Alpha"
                  : spawnKind === "spawn_hazard"
                  ? "Beta"
                  : "Gamma Shelter"}
                . Dashed line indicates the brain’s 4-step imagined trajectory.
              </p>
            </div>
            <div className="flex flex-wrap items-center gap-4 text-xs text-slate-600">
              <span>● Alpha ({state.agent.invertedPhysics ? "Hazard" : "Nutrient"})</span>
              <span>◆ Beta ({state.agent.invertedPhysics ? "Nutrient" : "Hazard"})</span>
              <span>□ Gamma (Shelter)</span>
            </div>
          </div>

          <div className="relative mt-3 flex flex-1 items-center justify-center min-h-[380px] lg:min-h-[460px]">
            <canvas
              ref={canvasRef}
              onClick={handleCanvasClick}
              onMouseMove={(e) => setCursorCoords(toWorldCoords(e.clientX, e.clientY))}
              onMouseLeave={() => setCursorCoords(null)}
              className="h-full w-full min-h-[380px] cursor-crosshair rounded border border-slate-200 bg-slate-50 lg:min-h-[460px]"
            />
            <div className="pointer-events-none absolute top-3 left-3 rounded border border-slate-200 bg-white/95 px-2.5 py-1 font-mono text-xs tabular-nums text-slate-700">
              agent ({state.agent.x.toFixed(2)}, {state.agent.y.toFixed(2)}) · θ{" "}
              {((state.agent.theta * 180) / Math.PI).toFixed(0)}°
            </div>
            {cursorCoords && (
              <div className="pointer-events-none absolute top-3 right-3 rounded border border-slate-200 bg-white/95 px-2.5 py-1 font-mono text-xs tabular-nums text-slate-700">
                probe ({cursorCoords.x.toFixed(2)}, {cursorCoords.y.toFixed(2)})
              </div>
            )}
            {state.multimodal && (
              <div className="pointer-events-none absolute bottom-3 left-3 rounded border border-slate-200 bg-white/95 px-2.5 py-1 font-mono text-[11px] tabular-nums text-slate-700">
                {state.agent.visionOccluded ? "VISION OCCLUDED · " : ""}
                vis {state.multimodal.visionEnergy.toFixed(2)} · olf{" "}
                {state.multimodal.olfactionEnergy.toFixed(2)} · acu{" "}
                {state.multimodal.acousticEnergy.toFixed(2)}
              </div>
            )}
          </div>
        </section>
      </div>

      {/* Bottom Time-Series & Expected Free Energy Tray */}
      <div className="grid grid-cols-1 gap-6 lg:grid-cols-12">
        {/* Dual-Curve SVG Trajectory */}
        <section className="rounded-lg border border-slate-200 bg-white p-4 lg:col-span-7">
          <div className="flex flex-wrap items-center justify-between gap-2">
            <div>
              <h2 className="text-sm font-semibold text-slate-900">
                Sensory Prediction Error & Homeostatic Wellbeing
              </h2>
              <div className="mt-0.5 flex items-center gap-4 text-xs text-slate-500">
                <span>― Sensory MSE (normalized)</span>
                <span>-- Homeostatic Wellbeing (0.62E + 0.38H)</span>
              </div>
            </div>
            {hoveredTrace && (
              <div className="font-mono text-xs tabular-nums text-slate-700">
                tick {hoveredTrace.tick} · MSE {hoveredTrace.predMse.toFixed(4)} · E{" "}
                {(hoveredTrace.energy * 100).toFixed(1)}% · H{" "}
                {(hoveredTrace.integrity * 100).toFixed(1)}%
              </div>
            )}
          </div>

          <div className="mt-3">
            {trace.length < 2 ? (
              <div className="flex h-40 items-center justify-center rounded border border-slate-200 bg-slate-50 text-xs text-slate-500">
                Collecting live telemetry points (samples every 10 ticks)...
              </div>
            ) : (
              <svg
                viewBox={`0 0 ${chartW} ${chartH}`}
                className="h-44 w-full overflow-visible"
                onMouseLeave={() => setHoveredTrace(null)}
              >
                {[0, 0.25, 0.5, 0.75, 1].map((frac) => {
                  const y = padT + (1 - frac) * plotH;
                  return (
                    <g key={frac}>
                      <line
                        x1={padL}
                        x2={padL + plotW}
                        y1={y}
                        y2={y}
                        stroke="#e2e8f0"
                        strokeWidth={1}
                      />
                      <text
                        x={padL - 6}
                        y={y + 3}
                        textAnchor="end"
                        className="fill-slate-400 font-mono text-[10px]"
                      >
                        {(frac * 100).toFixed(0)}%
                      </text>
                    </g>
                  );
                })}
                <path
                  d={wellPath}
                  fill="none"
                  stroke="#334155"
                  strokeWidth={1.75}
                  strokeDasharray="5 3"
                />
                <path d={msePath} fill="none" stroke="#0891b2" strokeWidth={2} />
                {trace.map((pt, idx) => {
                  const x =
                    padL + (trace.length > 1 ? (idx / (trace.length - 1)) * plotW : plotW * 0.5);
                  return (
                    <rect
                      key={pt.tick}
                      x={x - plotW / Math.max(20, trace.length * 2)}
                      y={padT}
                      width={Math.max(4, plotW / trace.length)}
                      height={plotH}
                      fill="transparent"
                      onMouseEnter={() => setHoveredTrace(pt)}
                    />
                  );
                })}
                {hoveredTrace && (
                  <line
                    x1={
                      padL +
                      (trace.indexOf(hoveredTrace) / Math.max(1, trace.length - 1)) * plotW
                    }
                    x2={
                      padL +
                      (trace.indexOf(hoveredTrace) / Math.max(1, trace.length - 1)) * plotW
                    }
                    y1={padT}
                    y2={padT + plotH}
                    stroke="#94a3b8"
                    strokeDasharray="2 2"
                  />
                )}
                <text
                  x={padL}
                  y={chartH - 6}
                  className="fill-slate-400 font-mono text-[10px]"
                >
                  t={trace[0].tick}
                </text>
                <text
                  x={padL + plotW}
                  y={chartH - 6}
                  textAnchor="end"
                  className="fill-slate-400 font-mono text-[10px]"
                >
                  t={trace[trace.length - 1].tick}
                </text>
              </svg>
            )}
          </div>
        </section>

        {/* Expected Free Energy Policy Table */}
        <section className="rounded-lg border border-slate-200 bg-white p-4 lg:col-span-5">
          <div className="flex items-center justify-between">
            <h2 className="text-sm font-semibold text-slate-900">
              Active Inference Policy Valuation
            </h2>
            <span className="font-mono text-xs tabular-nums text-slate-500">
              selected: {state.agent.chosenActionCode}
            </span>
          </div>
          <div className="mt-3 overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead>
                <tr className="border-b border-slate-200 text-slate-500">
                  <th className="py-1.5 font-medium">Action</th>
                  <th className="py-1.5 text-right font-medium">Pragmatic</th>
                  <th className="py-1.5 text-right font-medium">Epistemic</th>
                  <th className="py-1.5 text-right font-medium">Habit</th>
                  <th className="py-1.5 text-right font-medium">Total</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-slate-100 font-mono tabular-nums">
                {state.actionEfe.map((row) => {
                  const active = row.action === state.agent.chosenAction;
                  return (
                    <tr
                      key={row.code}
                      className={active ? "bg-cyan-50/70 text-slate-900 font-semibold" : "text-slate-700"}
                    >
                      <td className="py-1.5 pr-2">
                        {active ? `● ${row.code}` : row.code}
                      </td>
                      <td className="py-1.5 text-right">{row.pragmatic.toFixed(3)}</td>
                      <td className="py-1.5 text-right">{row.epistemic.toFixed(3)}</td>
                      <td className="py-1.5 text-right">{row.habit.toFixed(3)}</td>
                      <td className="py-1.5 text-right">{row.total.toFixed(3)}</td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>
        </section>
      </div>
    </div>
  );
}
