import { useState } from "react";
import { Activity, ArrowRight, BookOpen, CheckCircle2, Cpu, Database, GitBranch, Layers, ShieldAlert, Trash2 } from "lucide-react";
import type {
  BrainState,
  FhrrTestResponse,
  IngestKnowledgeResponse,
  Int4TestResponse,
  KnowledgeQueryResponse,
  MicrocortexTestResponse,
  ProofResult,
  ReasonOpResponse,
  SdmTestResponse,
  SsmTestResponse,
  TernaryTestResponse,
} from "../types";

interface ReasoningLabViewProps {
  state: BrainState;
  onRefresh: () => Promise<void>;
}

export function ReasoningLabView({ state, onRefresh }: ReasoningLabViewProps) {
  const [ante, setAnte] = useState("");
  const [cons, setCons] = useState("");
  const [negated, setNegated] = useState(false);
  const [conf, setConf] = useState("0.9");

  const [factName, setFactName] = useState("");
  const [factTruth, setFactTruth] = useState(true);

  const [qStart, setQStart] = useState("");
  const [qGoal, setQGoal] = useState("");
  const [qGoalNeg, setQGoalNeg] = useState(false);
  const [qMaxDepth, setQMaxDepth] = useState("8");

  const [sdmItems, setSdmItems] = useState("1024");
  const [sdmResult, setSdmResult] = useState<SdmTestResponse | null>(null);
  const [mcItems, setMcItems] = useState("10000");
  const [mcResult, setMcResult] = useState<MicrocortexTestResponse | null>(null);
  const [tcItems, setTcItems] = useState("15000");
  const [tcResult, setTcResult] = useState<TernaryTestResponse | null>(null);
  const [ssmDelay, setSsmDelay] = useState("512");
  const [ssmResult, setSsmResult] = useState<SsmTestResponse | null>(null);
  const [fhrrDepth, setFhrrDepth] = useState("6");
  const [fhrrResult, setFhrrResult] = useState<FhrrTestResponse | null>(null);
  const [int4Items, setInt4Items] = useState("10000");
  const [int4Result, setInt4Result] = useState<Int4TestResponse | null>(null);
  const [kbKey, setKbKey] = useState("");
  const [kbVal, setKbVal] = useState("");
  const [kbQuery, setKbQuery] = useState("");
  const [kbResult, setKbResult] = useState<KnowledgeQueryResponse | null>(null);
  const [lastQuery, setLastQuery] = useState<ProofResult | null>(null);
  const [busy, setBusy] = useState(false);
  const [msg, setMsg] = useState<{ kind: "ok" | "err"; text: string } | null>(null);

  const arch = state.architecture;
  const mem = state.memory;
  const planner = state.planner;
  const reasoning = state.reasoning;
  const proof = lastQuery ?? reasoning?.lastProof ?? null;

  const stateMb = arch ? arch.stateBytes / (1024 * 1024) : 0;
  const budgetMb = arch ? arch.budgetBytes / (1024 * 1024) : 90;
  const budgetPct = Math.min(100, (stateMb / budgetMb) * 100);

  const postReason = async (body: Record<string, unknown>) => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(body),
      });
      const data = (await res.json()) as ReasonOpResponse & SdmTestResponse;
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Operasi penalaran gagal");
      }
      await onRefresh();
      return data;
    } catch (err) {
      setMsg({
        kind: "err",
        text: err instanceof Error ? err.message : "Gagal terhubung ke mesin lokal",
      });
      return null;
    } finally {
      setBusy(false);
    }
  };

  const handleTeachRule = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!ante.trim() || !cons.trim()) return;
    const data = await postReason({
      op: "teach_rule",
      ante: ante.trim(),
      cons: cons.trim(),
      negated,
      conf: Number(conf) || 0.9,
    });
    if (data) {
      setMsg({
        kind: "ok",
        text: `Aturan tersimpan: ${ante.trim()} → ${negated ? "¬" : ""}${cons.trim()} (SDM writes: ${data.sdmWrites ?? 0})`,
      });
      setAnte("");
      setCons("");
    }
  };

  const handleAssertFact = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!factName.trim()) return;
    const data = await postReason({
      op: "assert_fact",
      fact: factName.trim(),
      truth: factTruth,
    });
    if (data) {
      setMsg({
        kind: "ok",
        text: `Fakta tersimpan: ${factName.trim()} = ${factTruth ? "BENAR" : "SALAH"}`,
      });
      setFactName("");
    }
  };

  const handleQuery = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!qStart.trim() || !qGoal.trim()) return;
    const data = await postReason({
      op: "query",
      start: qStart.trim(),
      goal: qGoal.trim(),
      goalNeg: qGoalNeg,
      maxDepth: Number(qMaxDepth) || 8,
    });
    if (data) {
      setLastQuery({
        entailed: Boolean(data.entailed),
        contradicted: Boolean(data.contradicted),
        depth: data.depth ?? 0,
        backtracks: data.backtracks ?? 0,
        confidence: data.confidence ?? 0,
        sdmChecked: data.sdmChecked ?? 0,
        sdmConfirmed: data.sdmConfirmed ?? 0,
        sdmSim: data.sdmSim ?? 0,
        resolvedStart: data.resolvedStart ?? qStart.trim(),
        resolvedGoal: data.resolvedGoal ?? qGoal.trim(),
        goalNegated: Boolean(data.goalNegated),
        note: data.note ?? "",
        path: data.path ?? [],
      });
    }
  };

  const handleSdmTest = async () => {
    const items = Math.max(16, Math.min(2048, Number(sdmItems) || 1024));
    const data = await postReason({ op: "sdm_test", items });
    if (data) {
      setSdmResult(data as SdmTestResponse);
      setMsg({
        kind: "ok",
        text: `Uji SDM-1024 (${data.items} item): Recall ${data.recallPct.toFixed(2)}%, Overwrite ${data.overwritePct.toFixed(2)}%, ${data.avgWriteUs.toFixed(2)} µs/write`,
      });
    }
  };

  const handleMicrocortexTest = async () => {
    const items = Math.max(100, Math.min(30000, Number(mcItems) || 10000));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "microcortex_test", items, probes: 16 }),
      });
      const data = (await res.json()) as MicrocortexTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji microcolumn gagal");
      setMcResult(data);
      setMsg({
        kind: "ok",
        text: `Uji INT8 Microcortex (${data.stored} pola): Clean@1 ${data.cleanPct.toFixed(2)}%, Noisy@1 ${data.noisyPct.toFixed(2)}%, ${data.avgQueryUs.toFixed(2)} µs/query`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji microcolumn" });
    } finally {
      setBusy(false);
    }
  };

  const handleTernaryTest = async () => {
    const items = Math.max(100, Math.min(30000, Number(tcItems) || 15000));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "ternary_test", items, probes: 32 }),
      });
      const data = (await res.json()) as TernaryTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji ternary bitplane gagal");
      setTcResult(data);
      setMsg({
        kind: "ok",
        text: `Uji 2-Bit Ternary (${data.stored} pola, ${data.simdArch ?? "CPU"}): Clean@1 ${data.cleanPct.toFixed(2)}%, Noisy@1 ${data.noisyPct.toFixed(2)}%, ${data.avgQueryUs.toFixed(2)} µs/query`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji ternary" });
    } finally {
      setBusy(false);
    }
  };

  const handleSsmTest = async () => {
    const delay = Math.max(16, Math.min(512, Number(ssmDelay) || 512));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "ssm_test", delay }),
      });
      const data = (await res.json()) as SsmTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji SelectiveSSM gagal");
      setSsmResult(data);
      setMsg({
        kind: "ok",
        text: `Uji SelectiveSSM (delay=${data.delay}): Akurasi ${data.accPct.toFixed(2)}%, ${data.usPerToken.toFixed(2)} µs/tok, ${(data.stateBytes / 1024).toFixed(2)} KB`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji SelectiveSSM" });
    } finally {
      setBusy(false);
    }
  };

  const handleFhrrTest = async () => {
    const depth = Math.max(1, Math.min(6, Number(fhrrDepth) || 6));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "fhrr_test", depth }),
      });
      const data = (await res.json()) as FhrrTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji FHRR gagal");
      setFhrrResult(data);
      setMsg({
        kind: "ok",
        text: `Uji FHRR Depth-${data.depth}: ${data.exactHits}/${data.depth} (${data.accPct.toFixed(1)}%), minSim=${data.minSim.toFixed(3)}`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji FHRR" });
    } finally {
      setBusy(false);
    }
  };

  const handleInt4Test = async () => {
    const items = Math.max(100, Math.min(20000, Number(int4Items) || 10000));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "int4_test", items }),
      });
      const data = (await res.json()) as Int4TestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji INT4 gagal");
      setInt4Result(data);
      setMsg({
        kind: "ok",
        text: `Uji INT4 (${data.stored} pola): Clean@1 ${data.cleanPct.toFixed(2)}%, Noisy@1 ${data.noisyPct.toFixed(2)}%, ${data.avgQueryUs.toFixed(2)} µs/q`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji INT4" });
    } finally {
      setBusy(false);
    }
  };

  const handleIngestKb = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!kbKey.trim() || !kbVal.trim()) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "ingest_knowledge", key: kbKey.trim(), value: kbVal.trim() }),
      });
      const data = (await res.json()) as IngestKnowledgeResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Gagal menyimpan konsep");
      await onRefresh();
      setMsg({
        kind: "ok",
        text: `Konsep "${data.key}" disimpan lokal ke INT4 slot #${data.slot} (total: ${data.int4Concepts} konsep).`,
      });
      setKbKey("");
      setKbVal("");
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menyimpan konsep" });
    } finally {
      setBusy(false);
    }
  };

  const handleQueryKb = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!kbQuery.trim()) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "knowledge_query", query: kbQuery.trim() }),
      });
      const data = (await res.json()) as KnowledgeQueryResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Gagal mencari konsep");
      setKbResult(data);
      await onRefresh();
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal mencari konsep" });
    } finally {
      setBusy(false);
    }
  };

  const handleClear = async () => {
    const data = await postReason({ op: "clear_knowledge" });
    if (data) {
      setLastQuery(null);
      setKbResult(null);
      setMsg({ kind: "ok", text: "Aturan, fakta, SDM-1024, INT8 Microcortex, Ternary, INT4 Bank, dan SelectiveSSM dikosongkan." });
    }
  };

  return (
    <div className="space-y-6">
      {/* Architecture & Budget Strip */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <div className="flex flex-wrap items-baseline justify-between gap-4">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Arsitektur {arch?.version ?? "LIVEBR10"} — 100% Lokal Non-Transformer ({arch?.simdArch ?? "SIMD"})
            </h2>
            <p className="mt-0.5 text-xs text-slate-500">
              {arch?.totalNeurons ? `${arch.totalNeurons.toLocaleString("id-ID")} neuron nyata` : "265.126 neuron nyata"} ·{" "}
              {arch?.totalSynapses ? `${(arch.totalSynapses / 1_000_000).toFixed(2)} juta sinaps` : "38,92 juta sinaps"} · SelectiveSSM (O(1)) + FHRR Depth-6 + 3-Timescale e-prop + Amygdala ({arch?.amygdalaMode === 0 ? "off" : arch?.amygdalaMode === 2 ? "always" : "NE-gated"}).
            </p>
          </div>
          <div className="font-mono text-xs tabular-nums text-slate-700">
            RAM Aktif: <span className="font-semibold text-slate-900">{stateMb.toFixed(2)} MB</span> / {budgetMb.toFixed(0)} MB
          </div>
        </div>

        <div className="mt-3 h-2 w-full overflow-hidden rounded-sm bg-slate-100">
          <div
            className="h-full bg-cyan-600 transition-all"
            style={{ width: `${Math.max(2, budgetPct)}%` }}
          />
        </div>

        <div className="mt-4 grid grid-cols-2 gap-4 border-t border-slate-100 pt-4 text-xs sm:grid-cols-4 lg:grid-cols-8 font-mono tabular-nums">
          <div>
            <div className="font-sans text-slate-500">Kolom ALIF</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              Z1={arch?.z1Dim ?? 512} · Z2={arch?.z2Dim ?? 96}
            </div>
          </div>
          <div>
            <div className="font-sans text-slate-500">DrDAM + Dendrit</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              H={arch?.hDim ?? 1536} · B{arch?.activeBranch ?? 0}/{arch?.dendriteBranches ?? 4}
            </div>
          </div>
          <div>
            <div className="font-sans text-slate-500">INT8 Micro</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem?.microcortexStored ?? 0}/{(mem?.microcortexCap ?? 65536).toLocaleString("id-ID")}
            </div>
            <div className="text-[10px] text-slate-500">q={mem?.microcortexQueries ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">Ternary 2b</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem?.ternaryStored ?? 0}/{(mem?.ternaryCap ?? 131072).toLocaleString("id-ID")}
            </div>
            <div className="text-[10px] text-slate-500">q={mem?.ternaryQueries ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">INT4 Bank</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem?.int4Concepts ?? 0} kb ({mem?.int4Stored ?? 0})
            </div>
            <div className="text-[10px] text-slate-500">q={mem?.int4Queries ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">SelectiveSSM</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {((mem?.ssmBytes ?? 12800) / 1024).toFixed(1)} KB
            </div>
            <div className="text-[10px] text-slate-500">step={mem?.ssmSteps ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">SDM-1024</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem ? `${mem.activeSlots}/${mem.sdmSlots}` : "0/1024"}
            </div>
            <div className="text-[10px] text-slate-500">q={mem?.totalQueries ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">Planner</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              d={planner?.depth ?? 4} · b={planner?.beamWidth ?? 4}
            </div>
            <div className="text-[10px] text-slate-500">esk={planner?.escalations ?? 0}</div>
          </div>
        </div>
      </section>

      {msg && (
        <div
          className={`rounded-md border px-4 py-2.5 text-xs ${
            msg.kind === "ok"
              ? "border-emerald-200 bg-emerald-50 text-emerald-800"
              : "border-rose-200 bg-rose-50 text-rose-800"
          }`}
        >
          {msg.text}
        </div>
      )}

      <div className="grid grid-cols-1 gap-6 lg:grid-cols-12">
        {/* Teach Rules & Facts */}
        <section className="space-y-5 rounded-lg border border-slate-200 bg-white p-5 lg:col-span-5">
          <div className="flex items-center justify-between gap-2">
            <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
              <GitBranch className="h-4 w-4 text-cyan-600" />
              Ajarkan Aturan & Fakta Lokal
            </h3>
            <button
              type="button"
              disabled={busy}
              onClick={() => void handleClear()}
              className="inline-flex items-center gap-1 rounded border border-slate-200 px-2 py-1 text-[11px] font-medium text-slate-600 hover:bg-slate-50 disabled:opacity-50"
            >
              <Trash2 className="h-3 w-3" />
              Kosongkan
            </button>
          </div>
          <p className="text-xs text-slate-500">
            Aturan ditulis ke graf kausal, slot FHRR ber-permutasi kedalaman, dan bank SDM-1024 yang juga di-query balik saat penalaran. Gunakan <span className="font-mono text-slate-700">itu</span> / <span className="font-mono text-slate-700">tadi</span> untuk merujuk entitas terakhir ({reasoning?.anaphoraRef ? <span className="font-mono font-semibold text-slate-900">{reasoning.anaphoraRef}</span> : "belum ada"}).
          </p>

          <form onSubmit={handleTeachRule} className="space-y-3 border-t border-slate-100 pt-4">
            <div className="text-xs font-medium text-slate-700">Tambah Aturan Sebab-Akibat</div>
            <div className="grid grid-cols-2 gap-2">
              <input
                value={ante}
                onChange={(e) => setAnte(e.target.value)}
                placeholder="Anteseden (mis. hujan)"
                className="rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
              <input
                value={cons}
                onChange={(e) => setCons(e.target.value)}
                placeholder="Konsekuen (mis. licin)"
                className="rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
            </div>
            <div className="flex flex-wrap items-center justify-between gap-3">
              <label className="flex items-center gap-1.5 text-xs text-slate-600">
                <input
                  type="checkbox"
                  checked={negated}
                  onChange={(e) => setNegated(e.target.checked)}
                />
                Negasi (¬konsekuen)
              </label>
              <label className="flex items-center gap-1.5 text-xs text-slate-600">
                Keyakinan
                <input
                  type="number"
                  step="0.05"
                  min="0.05"
                  max="1"
                  value={conf}
                  onChange={(e) => setConf(e.target.value)}
                  className="w-16 rounded border border-slate-300 px-2 py-1 font-mono text-xs"
                />
              </label>
              <button
                type="submit"
                disabled={busy || !ante.trim() || !cons.trim()}
                className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
              >
                Simpan Aturan
              </button>
            </div>
          </form>

          <form onSubmit={handleAssertFact} className="space-y-3 border-t border-slate-100 pt-4">
            <div className="text-xs font-medium text-slate-700">Tetapkan Fakta (Uji Kontradiksi & Overwrite)</div>
            <div className="flex flex-wrap items-center gap-2">
              <input
                value={factName}
                onChange={(e) => setFactName(e.target.value)}
                placeholder="Fakta (mis. aman)"
                className="min-w-[140px] flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
              <select
                value={factTruth ? "true" : "false"}
                onChange={(e) => setFactTruth(e.target.value === "true")}
                className="rounded-md border border-slate-300 px-2.5 py-1.5 text-xs"
              >
                <option value="true">BENAR</option>
                <option value="false">SALAH</option>
              </select>
              <button
                type="submit"
                disabled={busy || !factName.trim()}
                className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
              >
                Simpan Fakta
              </button>
            </div>
          </form>

          {/* Stored rules & facts lists */}
          <div className="space-y-3 border-t border-slate-100 pt-4 text-xs">
            <div className="flex justify-between font-medium text-slate-700">
              <span>Basis Aturan ({reasoning?.ruleCount ?? 0})</span>
              <span>Fakta ({reasoning?.factCount ?? 0})</span>
            </div>
            {(reasoning?.rules.length ?? 0) === 0 && (reasoning?.facts.length ?? 0) === 0 ? (
              <div className="rounded border border-slate-200 bg-slate-50 p-3 text-center text-slate-500">
                Belum ada aturan atau fakta lokal. Mesin memulai dari tabula rasa.
              </div>
            ) : (
              <div className="max-h-52 space-y-1 overflow-y-auto font-mono text-[11px] tabular-nums">
                {reasoning?.rules.map((r, idx) => (
                  <div
                    key={`${r.ante}-${r.cons}-${r.negated}-${idx}`}
                    className="flex items-center justify-between rounded border border-slate-100 bg-slate-50 px-2.5 py-1 text-slate-700"
                  >
                    <span>
                      {r.ante} → {r.negated ? "¬" : ""}{r.cons}
                    </span>
                    <span className="text-slate-500">{r.conf.toFixed(2)}</span>
                  </div>
                ))}
                {reasoning?.facts.map((f) => (
                  <div
                    key={f.fact}
                    className="flex items-center justify-between rounded border border-slate-100 bg-white px-2.5 py-1 text-slate-700"
                  >
                    <span>fakta({f.fact})</span>
                    <span className={f.truth ? "text-emerald-700" : "text-rose-700"}>
                      {f.truth ? "TRUE" : "FALSE"}
                    </span>
                  </div>
                ))}
              </div>
            )}
          </div>
        </section>

        {/* Multi-Hop Query & Proof Trace + SDM Benchmark */}
        <div className="space-y-6 lg:col-span-7">
          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <h3 className="text-sm font-semibold text-slate-900">
              Kueri Penalaran Multi-Hop & Pemangkasan Kontradiksi (System-2)
            </h3>
            <p className="mt-0.5 text-xs text-slate-500">
              Menjalankan DFS backtracking deterministik dengan deteksi siklus, pemeriksaan polaritas terhadap fakta, dan pelacakan cabang buntu.
            </p>

            <form onSubmit={handleQuery} className="mt-4 flex flex-wrap items-center gap-2">
              <input
                value={qStart}
                onChange={(e) => setQStart(e.target.value)}
                placeholder="Start (mis. hujan)"
                className="min-w-[130px] flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
              <ArrowRight className="h-3.5 w-3.5 text-slate-400" />
              <input
                value={qGoal}
                onChange={(e) => setQGoal(e.target.value)}
                placeholder="Goal (mis. jatuh)"
                className="min-w-[130px] flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
              <label className="flex items-center gap-1 text-xs text-slate-600">
                <input
                  type="checkbox"
                  checked={qGoalNeg}
                  onChange={(e) => setQGoalNeg(e.target.checked)}
                />
                ¬goal
              </label>
              <input
                type="number"
                min="1"
                max="16"
                value={qMaxDepth}
                onChange={(e) => setQMaxDepth(e.target.value)}
                aria-label="Max depth"
                className="w-14 rounded-md border border-slate-300 px-2 py-1.5 font-mono text-xs"
              />
              <button
                type="submit"
                disabled={busy || !qStart.trim() || !qGoal.trim()}
                className="rounded-md bg-slate-900 px-4 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
              >
                Lacak Rantai
              </button>
            </form>

            {proof && proof.resolvedStart ? (
              <div className="mt-4 rounded-md border border-slate-200 bg-slate-50 p-4 text-xs">
                <div className="flex flex-wrap items-center justify-between gap-2">
                  <div className="flex items-center gap-2 font-semibold">
                    {proof.entailed ? (
                      <>
                        <CheckCircle2 className="h-4 w-4 text-emerald-600" />
                        <span className="text-emerald-800">TERBUKTI (ENTAILED)</span>
                      </>
                    ) : proof.contradicted ? (
                      <>
                        <ShieldAlert className="h-4 w-4 text-rose-600" />
                        <span className="text-rose-800">KONTRADIKSI DIPANGKAS</span>
                      </>
                    ) : (
                      <span className="text-slate-700">TIDAK TERJANGKAU</span>
                    )}
                  </div>
                  <div className="font-mono tabular-nums text-slate-600">
                    depth={proof.depth} · backtracks={proof.backtracks} · conf={proof.confidence.toFixed(3)}
                  </div>
                </div>
                <div className="mt-2 font-mono text-[11px] text-slate-700">
                  {proof.resolvedStart} → {proof.goalNegated ? "¬" : ""}{proof.resolvedGoal}
                  {proof.path.length > 0 && (
                    <div className="mt-1.5 flex flex-wrap items-center gap-1.5">
                      {proof.path.map((step, i) => (
                        <span key={`${step}-${i}`} className="inline-flex items-center gap-1.5">
                          <span className="rounded border border-slate-300 bg-white px-2 py-0.5 font-semibold text-slate-900">
                            {step}
                          </span>
                          {i < proof.path.length - 1 && <span className="text-slate-400">→</span>}
                        </span>
                      ))}
                    </div>
                  )}
                </div>
                <div className="mt-2 flex flex-wrap items-center justify-between gap-2 text-slate-500">
                  <span>{proof.note}</span>
                  {(proof.sdmChecked ?? 0) > 0 && (
                    <span className="font-mono text-[11px] text-cyan-800">
                      SDM verifikasi: {proof.sdmConfirmed ?? 0}/{proof.sdmChecked} (sim={(proof.sdmSim ?? 0).toFixed(2)})
                    </span>
                  )}
                </div>
              </div>
            ) : (
              <div className="mt-4 rounded-md border border-slate-200 bg-slate-50 p-4 text-center text-xs text-slate-500">
                Belum ada jejak pembuktian. Tambahkan beberapa aturan berantai lalu jalankan kueri.
              </div>
            )}
          </section>

          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <Database className="h-4 w-4 text-cyan-600" />
                  Uji Langsung Memori Sparse Delta (SDM-1024)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Menguji penulisan asosiatif O(1), pemanggilan kembali Recall@1, dan penimpaan nilai (overwrite) langsung pada mesin C++ tanpa Transformer.
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={sdmItems}
                  onChange={(e) => setSdmItems(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="256">256 item</option>
                  <option value="512">512 item</option>
                  <option value="1024">1024 item</option>
                  <option value="2048">2048 item</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleSdmTest()}
                  className="rounded-md bg-cyan-700 px-3.5 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Jalankan Uji
                </button>
              </div>
            </div>

            <div className="mt-4 grid grid-cols-2 gap-4 border-t border-slate-100 pt-4 text-xs sm:grid-cols-4 font-mono tabular-nums">
              <div>
                <div className="font-sans text-slate-500">Total Write SDM</div>
                <div className="mt-0.5 font-semibold text-slate-900">{mem?.totalWrites ?? 0}</div>
              </div>
              <div>
                <div className="font-sans text-slate-500">Total Overwrite</div>
                <div className="mt-0.5 font-semibold text-slate-900">{mem?.totalOverwrites ?? 0}</div>
              </div>
              <div>
                <div className="font-sans text-slate-500">Bank Aktif</div>
                <div className="mt-0.5 font-semibold text-slate-900">
                  {mem?.activeSlots ?? 0} / {mem?.sdmSlots ?? 1024}
                </div>
              </div>
              <div>
                <div className="font-sans text-slate-500">Ukuran SDM</div>
                <div className="mt-0.5 font-semibold text-slate-900">
                  {((mem?.sdmBytes ?? 4194304) / (1024 * 1024)).toFixed(2)} MB
                </div>
              </div>
            </div>

            {sdmResult && (
              <div className="mt-4 grid grid-cols-2 gap-4 rounded-md border border-cyan-200 bg-cyan-50/50 p-3.5 text-xs sm:grid-cols-4 font-mono tabular-nums">
                <div>
                  <div className="font-sans text-slate-600">Recall@1 ({sdmResult.items})</div>
                  <div className="mt-0.5 text-sm font-bold text-cyan-800">
                    {sdmResult.recallPct.toFixed(2)}%
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Overwrite</div>
                  <div className="mt-0.5 text-sm font-bold text-cyan-800">
                    {sdmResult.overwritePct.toFixed(2)}%
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Latensi Tulis</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">
                    {sdmResult.avgWriteUs.toFixed(2)} µs/token
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Slot Terpakai</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">
                    {sdmResult.activeSlots} / {mem?.sdmSlots ?? 1024}
                  </div>
                </div>
              </div>
            )}
          </section>

          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <Cpu className="h-4 w-4 text-cyan-600" />
                  Uji INT8 Microcolumn Cortex (65.536 Neuron Nyata)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  512 mikrokolom × 128 neuron INT8 × 128 dimensi (8,39 juta sinaps dalam 8,38 MB RAM). Menulis engram nyata dengan kuantisasi baris & pencarian cepat probe-16.
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={mcItems}
                  onChange={(e) => setMcItems(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="5000">5.000 pola</option>
                  <option value="10000">10.000 pola</option>
                  <option value="20000">20.000 pola</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleMicrocortexTest()}
                  className="rounded-md bg-slate-900 px-3.5 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji INT8
                </button>
              </div>
            </div>

            {mcResult && (
              <div className="mt-4 grid grid-cols-2 gap-4 rounded-md border border-slate-200 bg-slate-50 p-3.5 text-xs sm:grid-cols-4 font-mono tabular-nums">
                <div>
                  <div className="font-sans text-slate-600">Clean@1 ({mcResult.stored})</div>
                  <div className="mt-0.5 text-sm font-bold text-emerald-700">
                    {mcResult.cleanPct.toFixed(2)}%
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Noisy@1 (σ=0.06)</div>
                  <div className="mt-0.5 text-sm font-bold text-cyan-800">
                    {mcResult.noisyPct.toFixed(2)}%
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Latensi Query</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">
                    {mcResult.avgQueryUs.toFixed(2)} µs/q
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Ukuran RAM</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">
                    {(mcResult.stateBytes / 1048576).toFixed(2)} MB
                  </div>
                </div>
              </div>
            )}
          </section>

          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <Layers className="h-4 w-4 text-cyan-600" />
                  Uji 2-Bit Ternary Bitplane Cortex (131.072 Neuron Nyata)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Kernel bit-sliced <span className="font-mono">POPCOUNT</span> portabel (x86/ARM NEON/WASM), 16,84 juta sinaps dalam 4,26 MB RAM, terhubung closed-loop ke aksi & familiaritas episodik.
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={tcItems}
                  onChange={(e) => setTcItems(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="5000">5.000 pola</option>
                  <option value="15000">15.000 pola</option>
                  <option value="30000">30.000 pola</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleTernaryTest()}
                  className="rounded-md bg-cyan-700 px-3.5 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Uji Ternary
                </button>
              </div>
            </div>

            {tcResult && (
              <div className="mt-4 grid grid-cols-2 gap-4 rounded-md border border-cyan-200 bg-cyan-50/50 p-3.5 text-xs sm:grid-cols-4 font-mono tabular-nums">
                <div>
                  <div className="font-sans text-slate-600">Clean@1 ({tcResult.stored})</div>
                  <div className="mt-0.5 text-sm font-bold text-emerald-700">
                    {tcResult.cleanPct.toFixed(2)}%
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Noisy@1 (σ=0.06)</div>
                  <div className="mt-0.5 text-sm font-bold text-cyan-800">
                    {tcResult.noisyPct.toFixed(2)}%
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Latensi Query</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">
                    {tcResult.avgQueryUs.toFixed(2)} µs/q
                  </div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Ukuran RAM</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">
                    {(tcResult.stateBytes / 1048576).toFixed(2)} MB
                  </div>
                </div>
              </div>
            )}
          </section>

          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <BookOpen className="h-4 w-4 text-cyan-600" />
                  Bank Pengetahuan Offline INT4 (65.536 Neuron · 4,35 MB)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Simpan & cari pasangan konsep → penjelasan 100% lokal (char n-gram + token bag ke INT4 packed + SDM-1024 + SelectiveSSM).
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={int4Items}
                  onChange={(e) => setInt4Items(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="5000">5.000 pola</option>
                  <option value="10000">10.000 pola</option>
                  <option value="20000">20.000 pola</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleInt4Test()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji INT4
                </button>
              </div>
            </div>

            <form onSubmit={handleIngestKb} className="mt-4 grid grid-cols-1 gap-2 border-t border-slate-100 pt-4 sm:grid-cols-12">
              <input
                value={kbKey}
                onChange={(e) => setKbKey(e.target.value)}
                placeholder="Konsep (mis. fotosintesis)"
                className="rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none sm:col-span-4"
              />
              <input
                value={kbVal}
                onChange={(e) => setKbVal(e.target.value)}
                placeholder="Penjelasan ringkas lokal..."
                className="rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none sm:col-span-6"
              />
              <button
                type="submit"
                disabled={busy || !kbKey.trim() || !kbVal.trim()}
                className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50 sm:col-span-2"
              >
                Simpan
              </button>
            </form>

            <form onSubmit={handleQueryKb} className="mt-2.5 flex items-center gap-2">
              <input
                value={kbQuery}
                onChange={(e) => setKbQuery(e.target.value)}
                placeholder="Cari konsep lokal (mis. proses daun cahaya)..."
                className="flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
              <button
                type="submit"
                disabled={busy || !kbQuery.trim()}
                className="rounded-md border border-slate-300 bg-white px-3.5 py-1.5 text-xs font-medium text-slate-800 hover:bg-slate-50 disabled:opacity-50"
              >
                Cari
              </button>
            </form>

            {kbResult && (
              <div className="mt-3 rounded-md border border-slate-200 bg-slate-50 p-3 text-xs">
                {kbResult.found ? (
                  <div>
                    <div className="flex items-center justify-between font-mono text-[11px] text-slate-600">
                      <span className="font-semibold text-slate-900">{kbResult.key}</span>
                      <span>sim={kbResult.sim.toFixed(3)}</span>
                    </div>
                    <p className="mt-1 text-slate-700">{kbResult.value}</p>
                  </div>
                ) : (
                  <div className="text-slate-500">Belum ditemukan konsep cocok (sim={kbResult.sim.toFixed(3)}).</div>
                )}
              </div>
            )}

            {int4Result && (
              <div className="mt-3 grid grid-cols-2 gap-4 rounded-md border border-slate-200 bg-slate-50 p-3.5 text-xs sm:grid-cols-4 font-mono tabular-nums">
                <div>
                  <div className="font-sans text-slate-600">Clean@1 ({int4Result.stored})</div>
                  <div className="mt-0.5 text-sm font-bold text-emerald-700">{int4Result.cleanPct.toFixed(2)}%</div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Noisy@1 (σ=0.06)</div>
                  <div className="mt-0.5 text-sm font-bold text-cyan-800">{int4Result.noisyPct.toFixed(2)}%</div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Latensi Query</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">{int4Result.avgQueryUs.toFixed(2)} µs/q</div>
                </div>
                <div>
                  <div className="font-sans text-slate-600">Ukuran RAM</div>
                  <div className="mt-0.5 text-sm font-bold text-slate-900">{(int4Result.stateBytes / 1048576).toFixed(2)} MB</div>
                </div>
              </div>
            )}
          </section>

          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <Activity className="h-4 w-4 text-cyan-600" />
                  Uji SelectiveSSM (O(1)) & FHRR Rekursif
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Memvalidasi memori sekuensial energy-selective (12,5 KB) dan unbind balik FHRR terpermutasi hingga kedalaman 6.
                </p>
              </div>
              <div className="flex flex-wrap items-center gap-2">
                <select
                  value={ssmDelay}
                  onChange={(e) => setSsmDelay(e.target.value)}
                  className="rounded-md border border-slate-300 px-2 py-1.5 font-mono text-xs"
                >
                  <option value="64">L=64</option>
                  <option value="256">L=256</option>
                  <option value="512">L=512</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleSsmTest()}
                  className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Uji SSM
                </button>
                <select
                  value={fhrrDepth}
                  onChange={(e) => setFhrrDepth(e.target.value)}
                  className="rounded-md border border-slate-300 px-2 py-1.5 font-mono text-xs"
                >
                  <option value="3">D=3</option>
                  <option value="4">D=4</option>
                  <option value="6">D=6</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleFhrrTest()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji FHRR
                </button>
              </div>
            </div>

            {(ssmResult || fhrrResult) && (
              <div className="mt-4 grid grid-cols-1 gap-3 sm:grid-cols-2 font-mono text-xs tabular-nums">
                {ssmResult && (
                  <div className="rounded-md border border-cyan-200 bg-cyan-50/50 p-3">
                    <div className="font-sans text-slate-600">SelectiveSSM (delay={ssmResult.delay})</div>
                    <div className="mt-1 text-sm font-bold text-emerald-700">
                      {ssmResult.accPct.toFixed(2)}% · {ssmResult.usPerToken.toFixed(2)} µs/tok
                    </div>
                    <div className="mt-0.5 text-[11px] text-slate-600">{(ssmResult.stateBytes / 1024).toFixed(2)} KB state</div>
                  </div>
                )}
                {fhrrResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">FHRR Unbind (depth={fhrrResult.depth}, D={fhrrResult.vsaDim})</div>
                    <div className="mt-1 text-sm font-bold text-slate-900">
                      {fhrrResult.exactHits}/{fhrrResult.depth} ({fhrrResult.accPct.toFixed(1)}%)
                    </div>
                    <div className="mt-0.5 text-[11px] text-slate-600">minSim={fhrrResult.minSim.toFixed(3)}</div>
                  </div>
                )}
              </div>
            )}
          </section>
        </div>
      </div>
    </div>
  );
}
