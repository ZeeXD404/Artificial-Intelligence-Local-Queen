import type { BrainState } from "../types";

interface CorticalFieldViewProps {
  state: BrainState;
}

function activationColor(v: number): string {
  const c = Math.max(-1, Math.min(1, v));
  if (c >= 0) {
    // Neutral off-white -> Calibrated Laser Cyan (#0891b2)
    const r = Math.round(248 - c * (248 - 8));
    const g = Math.round(250 - c * (250 - 145));
    const b = Math.round(252 - c * (252 - 178));
    return `rgb(${r}, ${g}, ${b})`;
  }
  const a = -c;
  // Neutral off-white -> Telemetry Amber (#d97706)
  const r = Math.round(248 - a * (248 - 217));
  const g = Math.round(250 - a * (250 - 119));
  const b = Math.round(252 - a * (252 - 6));
  return `rgb(${r}, ${g}, ${b})`;
}

export function CorticalFieldView({ state }: CorticalFieldViewProps) {
  const nm = state.neuromodulators;

  // 6-axis Spider / Radar Chart values normalized [0, 1]
  const axes = [
    { label: "DA+", val: Math.max(0, Math.min(1, 0.5 + nm.da)) },
    { label: "NE", val: Math.max(0, Math.min(1, nm.ne)) },
    { label: "ACh", val: Math.max(0, Math.min(1, nm.ach)) },
    { label: "5-HT", val: Math.max(0, Math.min(1, nm.serotonin)) },
    { label: "Epistemic", val: Math.max(0, Math.min(1, nm.epistemicDrive / 1.0)) },
    { label: "Pragmatic", val: Math.max(0, Math.min(1, nm.pragmaticDrive / 6.0)) },
  ];

  const cx = 130;
  const cy = 115;
  const maxR = 76;

  const polyPoints = axes
    .map((ax, i) => {
      const ang = -Math.PI / 2 + (i * 2 * Math.PI) / axes.length;
      const r = ax.val * maxR;
      return `${(cx + Math.cos(ang) * r).toFixed(1)},${(cy + Math.sin(ang) * r).toFixed(1)}`;
    })
    .join(" ");

  const sensorLabels = [
    ...Array.from({ length: 8 }, (_, r) => [
      `R${r} Alpha`,
      `R${r} Beta`,
      `R${r} Shelter`,
      `R${r} Wall`,
    ]).flat(),
    "Vel Fwd",
    "Vel Lat",
    "Energy",
    "Hunger",
    "Integrity",
    "Pain",
    "Front Alpha",
    "Front Beta",
    "Olf L Alpha",
    "Olf R Alpha",
    "Olf L Beta",
    "Olf R Beta",
    "Olf Alpha",
    "Olf Beta",
    "Olf Shelter",
    "Olf Total",
    "Acu L Beta",
    "Acu R Beta",
    "Acu Fwd Beta",
    "Acu Alpha",
    "Acu Shelter",
    "Whisker Fwd",
    "Whisker Left",
    "Whisker Back",
    "Whisker Right",
    "Loom Alpha",
    "Loom Beta",
    "Speed",
    "Olf Grad A",
    "Olf Grad B",
    "Cons Alpha",
    "Cons Beta",
  ];

  const sensorCount = state.sensors.length;
  const z1Count = state.z1.length;

  return (
    <div className="space-y-6">
      <div className="grid grid-cols-1 gap-6 lg:grid-cols-12">
        {/* Z1 Cortical Column Heatmap */}
        <section className="rounded-lg border border-slate-200 bg-white p-5 lg:col-span-7">
          <div className="flex flex-wrap items-center justify-between gap-2">
            <div>
              <h2 className="text-sm font-semibold text-slate-900">
                L4 / Z1 Sparse Cortical Columns ({z1Count} Neurons)
              </h2>
              <p className="mt-0.5 text-xs text-slate-500">
                Units 0–{sensorCount - 1} mirror multimodal topography; {sensorCount}–{z1Count - 1} enforce ALIF adaptive k-WTA competition fed by Active-Dendrite DrDAM (H={state.architecture?.hDim ?? 2048}, B={state.architecture?.dendriteBranches ?? 4}).
              </p>
            </div>
            <div className="flex items-center gap-2 font-mono text-xs text-slate-600 tabular-nums">
              <span>-1.0</span>
              <span className="inline-block h-2.5 w-16 rounded-sm bg-gradient-to-r from-amber-600 via-slate-100 to-cyan-600 border border-slate-200" />
              <span>+1.0</span>
            </div>
          </div>

          <div className="mt-4 grid grid-cols-16 gap-[2px] rounded border border-slate-200 bg-slate-200 p-[2px]">
            {state.z1.map((val, idx) => (
              <div
                key={idx}
                title={`Z1[${idx}] (${idx < sensorCount ? sensorLabels[idx] ?? `Ch ${idx}` : "k-WTA conjunctive"}): ${val.toFixed(3)}`}
                style={{ backgroundColor: activationColor(val) }}
                className="flex aspect-square items-center justify-center font-mono text-[8px] text-slate-900/80 tabular-nums"
              >
                {Math.abs(val) > 0.45 ? val.toFixed(1) : ""}
              </div>
            ))}
          </div>

          <div className="mt-5">
            <div className="flex items-center justify-between">
              <h3 className="text-xs font-semibold text-slate-800">
                Z2 Prefrontal Working Memory ({state.z2.length} Neurons)
              </h3>
              <span className="font-mono text-xs text-slate-500 tabular-nums">
                top-down active window: {nm.topDownActiveTicks} ticks
              </span>
            </div>
            <div className="mt-2 grid grid-cols-10 gap-[2px] rounded border border-slate-200 bg-slate-200 p-[2px]">
              {state.z2.map((val, idx) => (
                <div
                  key={idx}
                  title={`Z2[${idx}]: ${val.toFixed(3)}`}
                  style={{ backgroundColor: activationColor(val) }}
                  className="flex h-6 items-center justify-center font-mono text-[10px] text-slate-900/80 tabular-nums"
                >
                  {Math.abs(val) > 0.25 ? val.toFixed(1) : ""}
                </div>
              ))}
            </div>
          </div>

          {state.z3 && state.z3.length > 0 && (
            <div className="mt-5">
              <div className="flex items-center justify-between">
                <h3 className="text-xs font-semibold text-slate-800">
                  L3 / Z3 Abstract Concept Columns ({state.z3.length} Neurons · HierPC Top)
                </h3>
                <span className="font-mono text-xs text-cyan-700 tabular-nums">
                  Kuramoto R={state.bioCircuits?.kuramotoR?.toFixed(3) ?? "0.000"} · Astro Ca={state.bioCircuits?.astroMean?.toFixed(3) ?? "0.000"}
                </span>
              </div>
              <div className="mt-2 grid grid-cols-12 gap-[2px] rounded border border-slate-200 bg-slate-200 p-[2px]">
                {state.z3.map((val, idx) => (
                  <div
                    key={idx}
                    title={`Z3[${idx}]: ${val.toFixed(3)}`}
                    style={{ backgroundColor: activationColor(val) }}
                    className="flex h-6 items-center justify-center font-mono text-[10px] text-slate-900/80 tabular-nums"
                  >
                    {Math.abs(val) > 0.20 ? val.toFixed(1) : ""}
                  </div>
                ))}
              </div>
            </div>
          )}
        </section>

        {/* Neuromodulator Spider Radar */}
        <section className="rounded-lg border border-slate-200 bg-white p-5 lg:col-span-5">
          <h2 className="text-sm font-semibold text-slate-900">
            Neuromodulatory & Drive Calibration
          </h2>
          <p className="mt-0.5 text-xs text-slate-500">
            Real-time gain across Dopamine, Norepinephrine, Acetylcholine, Serotonin, and Active Inference drives.
          </p>

          <div className="mt-2 flex justify-center">
            <svg viewBox="0 0 260 230" className="h-60 w-64">
              {[0.25, 0.5, 0.75, 1.0].map((ring) => {
                const pts = axes
                  .map((_, i) => {
                    const ang = -Math.PI / 2 + (i * 2 * Math.PI) / axes.length;
                    const r = ring * maxR;
                    return `${(cx + Math.cos(ang) * r).toFixed(1)},${(cy + Math.sin(ang) * r).toFixed(1)}`;
                  })
                  .join(" ");
                return (
                  <polygon
                    key={ring}
                    points={pts}
                    fill="none"
                    stroke="#e2e8f0"
                    strokeWidth={1}
                  />
                );
              })}
              {axes.map((ax, i) => {
                const ang = -Math.PI / 2 + (i * 2 * Math.PI) / axes.length;
                const x2 = cx + Math.cos(ang) * maxR;
                const y2 = cy + Math.sin(ang) * maxR;
                const lx = cx + Math.cos(ang) * (maxR + 18);
                const ly = cy + Math.sin(ang) * (maxR + 16);
                return (
                  <g key={ax.label}>
                    <line x1={cx} y1={cy} x2={x2} y2={y2} stroke="#cbd5e1" strokeWidth={1} />
                    <text
                      x={lx}
                      y={ly + 3}
                      textAnchor="middle"
                      className="fill-slate-600 font-mono text-[10px]"
                    >
                      {ax.label}
                    </text>
                  </g>
                );
              })}
              <polygon
                points={polyPoints}
                fill="rgba(6, 182, 212, 0.18)"
                stroke="#0891b2"
                strokeWidth={2}
              />
            </svg>
          </div>

          <div className="mt-2 grid grid-cols-2 gap-x-6 gap-y-2 border-t border-slate-200 pt-3 font-mono text-xs tabular-nums">
            <div className="flex justify-between">
              <span className="text-slate-500">DA (TD Error)</span>
              <span className="text-slate-900">{nm.da.toFixed(4)}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">NE (Surprise)</span>
              <span className="text-slate-900">{nm.ne.toFixed(4)}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">ACh (Plasticity)</span>
              <span className="text-slate-900">{nm.ach.toFixed(4)}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">5-HT (Calm)</span>
              <span className="text-slate-900">{nm.serotonin.toFixed(4)}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">Sensory MSE</span>
              <span className="text-slate-900">{nm.predMse.toFixed(4)}</span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">Forward MSE</span>
              <span className="text-slate-900">{nm.forwardMse.toFixed(4)}</span>
            </div>
          </div>

          {state.multimodal && (
            <div className="mt-4 border-t border-slate-200 pt-3">
              <div className="flex items-center justify-between text-xs">
                <span className="font-semibold text-slate-800">
                  Thousand-Brains Column Consensus
                </span>
                <span className="font-mono text-[11px] text-slate-500">
                  {state.multimodal.visionOccluded ? "Vision Occluded" : "All 3 Active"}
                </span>
              </div>
              <div className="mt-2 grid grid-cols-3 gap-2 font-mono text-xs tabular-nums">
                <div className="rounded border border-slate-200 bg-slate-50 p-2">
                  <div className="text-[10px] text-slate-500">Vision (32d)</div>
                  <div className="mt-0.5 font-semibold text-slate-900">
                    {state.multimodal.visionEnergy.toFixed(3)}
                  </div>
                </div>
                <div className="rounded border border-slate-200 bg-slate-50 p-2">
                  <div className="text-[10px] text-slate-500">Olfaction (8d)</div>
                  <div className="mt-0.5 font-semibold text-cyan-700">
                    {state.multimodal.olfactionEnergy.toFixed(3)}
                  </div>
                </div>
                <div className="rounded border border-slate-200 bg-slate-50 p-2">
                  <div className="text-[10px] text-slate-500">Acu+Tact (24d)</div>
                  <div className="mt-0.5 font-semibold text-amber-700">
                    {state.multimodal.acousticEnergy.toFixed(3)}
                  </div>
                </div>
              </div>
            </div>
          )}

          {state.bioCircuits && (
            <div className="mt-4 border-t border-slate-200 pt-3">
              <div className="flex items-center justify-between text-xs">
                <span className="font-semibold text-slate-800">
                  Subcortical Circuits (Cerebellum · TRN · Amygdala)
                </span>
                <span className="font-mono text-[11px] text-slate-500">
                  Ch 32–63 Threat Guard
                </span>
              </div>
              <div className="mt-2 grid grid-cols-3 gap-2 font-mono text-xs tabular-nums">
                <div className="rounded border border-slate-200 bg-slate-50 p-2">
                  <div className="text-[10px] text-slate-500">Cerebellar MSE</div>
                  <div className="mt-0.5 font-semibold text-slate-900">
                    {state.bioCircuits.cbMse.toFixed(4)}
                  </div>
                </div>
                <div className="rounded border border-slate-200 bg-slate-50 p-2">
                  <div className="text-[10px] text-slate-500">TRN Gate Mean/Max</div>
                  <div className="mt-0.5 font-semibold text-cyan-700">
                    {state.bioCircuits.trnMean.toFixed(2)} / {state.bioCircuits.trnMax.toFixed(2)}
                  </div>
                </div>
                <div className="rounded border border-slate-200 bg-slate-50 p-2">
                  <div className="text-[10px] text-slate-500">Amygdala Threat</div>
                  <div className="mt-0.5 font-semibold text-amber-700">
                    {state.bioCircuits.amygdalaThreat.toFixed(3)}
                  </div>
                </div>
              </div>
              {typeof state.bioCircuits.tbAgreement === "number" && (
                <div className="mt-2 grid grid-cols-2 gap-2 font-mono text-xs tabular-nums">
                  <div className="rounded border border-slate-200 bg-slate-50 p-2">
                    <div className="text-[10px] text-slate-500">3-Col Consensus Agreement</div>
                    <div className="mt-0.5 font-semibold text-emerald-700">
                      {(state.bioCircuits.tbAgreement * 100).toFixed(0)}% ({Math.round(state.bioCircuits.tbAgreement * 3)}/3 col)
                    </div>
                  </div>
                  <div className="rounded border border-slate-200 bg-slate-50 p-2">
                    <div className="text-[10px] text-slate-500">Consensus Margin Conf</div>
                    <div className="mt-0.5 font-semibold text-cyan-700">
                      {(state.bioCircuits.tbConsensusConf ?? 0).toFixed(3)}
                    </div>
                  </div>
                </div>
              )}
              {typeof state.bioCircuits.bgGo === "number" && (
                <div className="mt-2 grid grid-cols-3 gap-2 font-mono text-xs tabular-nums">
                  <div className="rounded border border-slate-200 bg-slate-50 p-2">
                    <div className="text-[10px] text-slate-500">BG D1 Go / D2 NoGo</div>
                    <div className="mt-0.5 font-semibold text-slate-900">
                      {state.bioCircuits.bgGo.toFixed(2)} / {(state.bioCircuits.bgNoGo ?? 0).toFixed(2)}
                    </div>
                  </div>
                  <div className="rounded border border-slate-200 bg-slate-50 p-2">
                    <div className="text-[10px] text-slate-500">5-HT Horizon γ</div>
                    <div className="mt-0.5 font-semibold text-emerald-700">
                      {(state.bioCircuits.fiveHtHorizon ?? 0.85).toFixed(3)}
                    </div>
                  </div>
                  <div className="rounded border border-slate-200 bg-slate-50 p-2">
                    <div className="text-[10px] text-slate-500">CAN Drift Error</div>
                    <div className="mt-0.5 font-semibold text-cyan-700">
                      {(state.bioCircuits.canError ?? 0).toFixed(3)}
                    </div>
                  </div>
                </div>
              )}
            </div>
          )}
        </section>
      </div>

      {/* Unified Cortico-Thalamic Global Workspace (CTGW) */}
      {state.ctgw && (
        <section className="rounded-lg border border-slate-200 bg-white p-5">
          <div className="flex flex-wrap items-center justify-between gap-2">
            <div>
              <h2 className="text-sm font-semibold text-slate-900">
                Cortico-Thalamic Global Workspace (CTGW — 6 Concurrent Cognitive Streams)
              </h2>
              <p className="mt-0.5 text-xs text-slate-500">
                Kuramoto phase synchrony + GNW non-linear ignition settling without switchboard if/else routing.
              </p>
            </div>
            <div className="flex flex-wrap items-center gap-3 font-mono text-xs tabular-nums">
              <span className="text-slate-700">
                Winner: <span className="font-semibold text-cyan-700">{state.ctgw.dominantName}</span>
              </span>
              <span className="text-slate-600">R={state.ctgw.kuramotoR.toFixed(3)}</span>
              <span className="text-slate-600">Ign={state.ctgw.globalIgnition.toFixed(3)}</span>
              <span className="text-slate-500">settles={state.ctgw.settles}</span>
              {state.ctgw.abstained && (
                <span className="border border-amber-300 bg-amber-50 px-1.5 py-0.5 text-[11px] font-semibold text-amber-800">
                  EP-ABSTAIN
                </span>
              )}
            </div>
          </div>

          <div className="mt-4 grid grid-cols-1 gap-3 sm:grid-cols-2 lg:grid-cols-3">
            {state.ctgw.streams.map((s, idx) => {
              const isDominant = idx === state.ctgw?.dominantStream;
              return (
                <div
                  key={`${s.name}-${idx}`}
                  className={`rounded border p-3 text-xs ${
                    isDominant
                      ? "border-cyan-500 bg-cyan-50/50"
                      : "border-slate-200 bg-slate-50"
                  }`}
                >
                  <div className="flex items-center justify-between font-mono text-[11px]">
                    <span className="font-semibold text-slate-900">{s.name}</span>
                    <span className={s.ignited ? "font-semibold text-cyan-700" : "text-slate-500"}>
                      {s.ignited ? "IGNITED" : "sub-thr"}
                    </span>
                  </div>
                  <div className="mt-2 h-1.5 w-full overflow-hidden rounded-sm bg-slate-200">
                    <div
                      className={`h-full ${isDominant ? "bg-cyan-600" : "bg-slate-500"}`}
                      style={{ width: `${Math.max(2, Math.min(100, s.activation * 100))}%` }}
                    />
                  </div>
                  <div className="mt-1.5 flex items-center justify-between font-mono text-[10px] text-slate-600 tabular-nums">
                    <span>act={s.activation.toFixed(3)}</span>
                    <span>drv={s.drive.toFixed(3)}</span>
                    <span>φ={s.phase.toFixed(2)}</span>
                  </div>
                  {s.summary && (
                    <div className="mt-1 truncate text-[11px] text-slate-600" title={s.summary}>
                      {s.summary}
                    </div>
                  )}
                </div>
              );
            })}
          </div>
        </section>
      )}

      {/* Dynamic NxN (24x24 CAN) Entorhinal Allocentric Cognitive Map */}
      {state.cognitiveMap && state.cognitiveMap.cells.length > 0 && (() => {
        const mapSize = state.cognitiveMap.size || Math.round(Math.sqrt(state.cognitiveMap.cells.length)) || 24;
        return (
          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-2">
              <div>
                <h2 className="text-sm font-semibold text-slate-900">
                  Entorhinal {mapSize}×{mapSize} Continuous Attractor Cognitive Map (CAN)
                </h2>
                <p className="mt-0.5 text-xs text-slate-500">
                  Bilinear velocity-advected continuous attractor bump with decaying place-valence memory for blind spatial recall.
                </p>
              </div>
              <span className="font-mono text-xs text-slate-600 tabular-nums">
                est ({state.cognitiveMap.estX.toFixed(2)}, {state.cognitiveMap.estY.toFixed(2)}) · θ{" "}
                {((state.cognitiveMap.estTheta * 180) / Math.PI).toFixed(0)}°
              </span>
            </div>

            <div className="mt-4 grid grid-cols-1 gap-6 md:grid-cols-12 md:items-center">
              <div className="md:col-span-5">
                <div
                  className="mx-auto grid max-w-[300px] gap-[1px] rounded border border-slate-200 bg-slate-200 p-[2px]"
                  style={{ gridTemplateColumns: `repeat(${mapSize}, minmax(0, 1fr))` }}
                >
                  {Array.from({ length: mapSize }, (_, rowTop) => {
                    const iy = mapSize - 1 - rowTop;
                    return Array.from({ length: mapSize }, (_, ix) => {
                      const idx = iy * mapSize + ix;
                      const val = state.cognitiveMap?.cells[idx] ?? 0;
                      const agentIx = Math.max(
                        0,
                        Math.min(mapSize - 1, Math.floor(((state.cognitiveMap?.estX ?? 0) + 1) * (mapSize / 2)))
                      );
                      const agentIy = Math.max(
                        0,
                        Math.min(mapSize - 1, Math.floor(((state.cognitiveMap?.estY ?? 0) + 1) * (mapSize / 2)))
                      );
                      const isHere = ix === agentIx && iy === agentIy;
                      return (
                        <div
                          key={`${ix}-${iy}`}
                          title={`Cell (${ix},${iy}): place_val=${val.toFixed(3)}`}
                          style={{ backgroundColor: activationColor(val) }}
                          className={`flex aspect-square items-center justify-center font-mono text-[7px] tabular-nums ${
                            isHere ? "ring-1 ring-slate-900 font-bold text-slate-950" : "text-slate-700"
                          }`}
                        >
                          {isHere ? "◎" : ""}
                        </div>
                      );
                    });
                  })}
                </div>
              </div>

              <div className="space-y-2 text-xs text-slate-600 md:col-span-7">
                <div className="flex items-center justify-between border-b border-slate-100 pb-2">
                  <span>Cyan cells (+valence)</span>
                  <span className="font-mono text-cyan-700 tabular-nums">Nutrient / Shelter trace</span>
                </div>
                <div className="flex items-center justify-between border-b border-slate-100 pb-2">
                  <span>Amber cells (-valence)</span>
                  <span className="font-mono text-amber-700 tabular-nums">Hazard / Wall collision trace</span>
                </div>
                <div className="flex items-center justify-between">
                  <span>Marked cell (◎)</span>
                  <span className="font-mono text-slate-900 tabular-nums">Current path-integrated ego pose</span>
                </div>
              </div>
            </div>
          </section>
        );
      })()}

      {/* 64-Channel Predictive Coding Comparison */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <div className="flex flex-wrap items-center justify-between gap-2">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Sensory Input vs Generative Top-Down Prediction ({sensorCount} Channels)
            </h2>
            <p className="mt-0.5 text-xs text-slate-500">
              Direct 64-dim multimodal sensory vector s_obs compared with precision-weighted column reconstructions (W_vis, W_olf, W_acu · Z1).
            </p>
          </div>
          <div className="flex items-center gap-4 text-xs text-slate-600">
            <span>■ Observed s_obs</span>
            <span className="text-cyan-700">■ Predicted s_hat</span>
          </div>
        </div>

        <div className="mt-4 grid grid-cols-2 gap-3 sm:grid-cols-4 lg:grid-cols-5">
          {state.sensors.map((obs, idx) => {
            const pred = state.predictedSensors[idx] ?? 0;
            const err = Math.abs(obs - pred);
            return (
              <div key={idx} className="rounded border border-slate-200 bg-slate-50 p-2">
                <div className="flex items-center justify-between font-mono text-[11px] text-slate-600 tabular-nums">
                  <span className="truncate">{sensorLabels[idx] ?? `Ch ${idx}`}</span>
                  <span>Δ{err.toFixed(2)}</span>
                </div>
                <div className="mt-1.5 space-y-1">
                  <div className="h-1.5 w-full overflow-hidden rounded-sm bg-slate-200">
                    <div
                      className="h-full bg-slate-700"
                      style={{ width: `${Math.min(100, Math.abs(obs) * 100)}%` }}
                    />
                  </div>
                  <div className="h-1.5 w-full overflow-hidden rounded-sm bg-slate-200">
                    <div
                      className="h-full bg-cyan-600"
                      style={{ width: `${Math.min(100, Math.abs(pred) * 100)}%` }}
                    />
                  </div>
                </div>
              </div>
            );
          })}
        </div>
      </section>
    </div>
  );
}
