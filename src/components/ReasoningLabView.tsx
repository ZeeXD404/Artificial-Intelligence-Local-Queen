import { useState } from "react";
import { Activity, ArrowRight, BookOpen, CheckCircle2, Compass, Cpu, Database, FlaskConical, GitBranch, Layers, MessageSquare, ShieldAlert, Sparkles, Trash2 } from "lucide-react";
import type {
  AbduceObserveResponse,
  AnalogySolveResponse,
  AnalogyTestResponse,
  BgCanTestResponse,
  BrainState,
  BrocaMonitorTestResponse,
  CounterfactualQueryResponse,
  CreativeBlendResponse,
  DoCalculusTestResponse,
  DoQueryResponse,
  FhrrTestResponse,
  HierPcKuramotoTestResponse,
  IngestKnowledgeResponse,
  Int4TestResponse,
  KnowledgeQueryResponse,
  LmCoherenceTestResponse,
  MicrocortexTestResponse,
  MorphemeTestResponse,
  NeuralConceptTestResponse,
  ProofResult,
  ReasonOpResponse,
  SdmTestResponse,
  SelSsm3TestResponse,
  SsmLmCompleteResponse,
  SsmLmTrainResponse,
  SsmTestResponse,
  TernaryTestResponse,
  TheoryTestResponse,
  ThinkSpeakResponse,
  ThoughtSpeakTestResponse,
  Titans128TestResponse,
  TitansTestResponse,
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

  const [sdmItems, setSdmItems] = useState("2048");
  const [sdmResult, setSdmResult] = useState<SdmTestResponse | null>(null);
  const [mcItems, setMcItems] = useState("25000");
  const [mcResult, setMcResult] = useState<MicrocortexTestResponse | null>(null);
  const [tcItems, setTcItems] = useState("50000");
  const [tcResult, setTcResult] = useState<TernaryTestResponse | null>(null);
  const [ssmDelay, setSsmDelay] = useState("512");
  const [ssmResult, setSsmResult] = useState<SsmTestResponse | null>(null);
  const [fhrrDepth, setFhrrDepth] = useState("6");
  const [fhrrResult, setFhrrResult] = useState<FhrrTestResponse | null>(null);
  const [int4Items, setInt4Items] = useState("25000");
  const [int4Result, setInt4Result] = useState<Int4TestResponse | null>(null);
  const [kbKey, setKbKey] = useState("");
  const [kbVal, setKbVal] = useState("");
  const [kbQuery, setKbQuery] = useState("");
  const [kbResult, setKbResult] = useState<KnowledgeQueryResponse | null>(null);
  const [thinkPrompt, setThinkPrompt] = useState("");
  const [thinkResult, setThinkResult] = useState<ThinkSpeakResponse | null>(null);
  const [tsResult, setTsResult] = useState<ThoughtSpeakTestResponse | null>(null);
  const [bmEta, setBmEta] = useState("1.2");
  const [bmResult, setBmResult] = useState<BrocaMonitorTestResponse | null>(null);
  const [ncResult, setNcResult] = useState<NeuralConceptTestResponse | null>(null);
  const [lmCohResult, setLmCohResult] = useState<LmCoherenceTestResponse | null>(null);
  const [lmTrainText, setLmTrainText] = useState("");
  const [lmPrompt, setLmPrompt] = useState("");
  const [lmComplete, setLmComplete] = useState<SsmLmCompleteResponse | null>(null);
  const [titansResult, setTitansResult] = useState<TitansTestResponse | null>(null);
  const [analogyTestResult, setAnalogyTestResult] = useState<AnalogyTestResponse | null>(null);
  const [theoryTestResult, setTheoryTestResult] = useState<TheoryTestResponse | null>(null);
  const [morphemeTestResult, setMorphemeTestResult] = useState<MorphemeTestResponse | null>(null);
  const [hierPcResult, setHierPcResult] = useState<HierPcKuramotoTestResponse | null>(null);
  const [bgCanResult, setBgCanResult] = useState<BgCanTestResponse | null>(null);
  const [doCalcResult, setDoCalcResult] = useState<DoCalculusTestResponse | null>(null);
  const [titans128Result, setTitans128Result] = useState<Titans128TestResponse | null>(null);
  const [selSsm3Result, setSelSsm3Result] = useState<SelSsm3TestResponse | null>(null);
  const [doX, setDoX] = useState("");
  const [doY, setDoY] = useState("");
  const [doXVal, setDoXVal] = useState(true);
  const [doQueryRes, setDoQueryRes] = useState<DoQueryResponse | null>(null);
  const [cfOn, setCfOn] = useState("");
  const [cfOff, setCfOff] = useState("");
  const [cfPred, setCfPred] = useState("");
  const [cfVal, setCfVal] = useState(true);
  const [cfTarget, setCfTarget] = useState("");
  const [cfRes, setCfRes] = useState<CounterfactualQueryResponse | null>(null);
  const [anA, setAnA] = useState("");
  const [anB, setAnB] = useState("");
  const [anC, setAnC] = useState("");
  const [analogyResult, setAnalogyResult] = useState<AnalogySolveResponse | null>(null);
  const [blendA, setBlendA] = useState("");
  const [blendB, setBlendB] = useState("");
  const [blendResult, setBlendResult] = useState<CreativeBlendResponse | null>(null);
  const [obsPresent, setObsPresent] = useState("");
  const [obsAbsent, setObsAbsent] = useState("");
  const [obsTarget, setObsTarget] = useState("");
  const [abduceResult, setAbduceResult] = useState<AbduceObserveResponse | null>(null);
  const [lastQuery, setLastQuery] = useState<ProofResult | null>(null);
  const [busy, setBusy] = useState(false);
  const [msg, setMsg] = useState<{ kind: "ok" | "err"; text: string } | null>(null);

  const arch = state.architecture;
  const mem = state.memory;
  const planner = state.planner;
  const reasoning = state.reasoning;
  const proof = lastQuery ?? reasoning?.lastProof ?? null;

  const stateMb = arch ? arch.stateBytes / (1024 * 1024) : 0;
  const budgetMb = arch ? arch.budgetBytes / (1024 * 1024) : 250;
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
    const items = Math.max(16, Math.min(4096, Number(sdmItems) || 2048));
    const data = await postReason({ op: "sdm_test", items });
    if (data) {
      setSdmResult(data as SdmTestResponse);
      setMsg({
        kind: "ok",
        text: `Uji SDM-2048 (${data.items} item): Recall ${data.recallPct.toFixed(2)}%, Overwrite ${data.overwritePct.toFixed(2)}%, ${data.avgWriteUs.toFixed(2)} µs/write`,
      });
    }
  };

  const handleMicrocortexTest = async () => {
    const items = Math.max(100, Math.min(60000, Number(mcItems) || 25000));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "microcortex_test", items, probes: 24 }),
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
    const items = Math.max(100, Math.min(80000, Number(tcItems) || 50000));
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "ternary_test", items, probes: 48 }),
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
    const items = Math.max(100, Math.min(60000, Number(int4Items) || 25000));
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

  const handleThinkSpeak = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "think_speak", text: thinkPrompt.trim() }),
      });
      const data = (await res.json()) as ThinkSpeakResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Gagal merakit kalimat");
      setThinkResult(data);
      await onRefresh();
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan Broca-Wernicke" });
    } finally {
      setBusy(false);
    }
  };

  const handleThoughtSpeakTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "thought_speak_test" }),
      });
      const data = (await res.json()) as ThoughtSpeakTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji Zero-Shot OOV gagal");
      setTsResult(data);
      setMsg({
        kind: "ok",
        text: `Uji Broca-Wernicke OOV: Exact=${data.zeroShotEmPct.toFixed(1)}%, Slip-SemOK=${data.slipSemOkPct.toFixed(1)}%, repairs=${data.repairs}, ${data.usPerToken.toFixed(2)} µs/tok`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji Broca-Wernicke" });
    } finally {
      setBusy(false);
    }
  };

  const handleBrocaMonitorTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "broca_monitor_test", eta: Number(bmEta) || 1.0 }),
      });
      const data = (await res.json()) as BrocaMonitorTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji self-monitor gagal");
      setBmResult(data);
      setMsg({
        kind: "ok",
        text: `Self-Monitor (eta=${data.eta.toFixed(2)}): NoMon Halluc=${data.noMonHallucPct.toFixed(1)}% → Monitor Halluc=${data.monHallucPct.toFixed(1)}% (Exact=${data.monExactPct.toFixed(1)}%, Abstain=${data.monAbstainPct.toFixed(1)}%)`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji self-monitor" });
    } finally {
      setBusy(false);
    }
  };

  const handleNeuralConceptTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "neural_concept_test" }),
      });
      const data = (await res.json()) as NeuralConceptTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji NeuralConceptualizer gagal");
      setNcResult(data);
      setMsg({
        kind: "ok",
        text: `Uji Dendritic NMDA+DFA: Pre ${data.preMeanFacetPct.toFixed(1)}% → Post ${data.postMeanFacetPct.toFixed(1)}% (Action=${data.actionAccPct.toFixed(1)}%)`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji NeuralConceptualizer" });
    } finally {
      setBusy(false);
    }
  };

  const handleLmCoherenceTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "lm_coherence_test" }),
      });
      const data = (await res.json()) as LmCoherenceTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji koherensi SelSSM-3L gagal");
      setLmCohResult(data);
      setMsg({
        kind: "ok",
        text: `Uji SelSSM-3L + ALIF: AmbigSteer=${data.ambigSteerExactPct.toFixed(1)}%, AdjRepeat=${data.adjRepeatPct.toFixed(2)}% (vocab=${data.vocabSize})`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji koherensi LM" });
    } finally {
      setBusy(false);
    }
  };

  const handleLmTrain = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!lmTrainText.trim()) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "ssm_lm_train", text: lmTrainText.trim(), epochs: 6 }),
      });
      const data = (await res.json()) as SsmLmTrainResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Gagal melatih LM");
      await onRefresh();
      setMsg({
        kind: "ok",
        text: `SelSSM-3L dilatih: loss=${data.loss.toFixed(4)}, vocab=${data.lmVocabSize}, seq=${data.lmSeqsTrained}`,
      });
      setLmTrainText("");
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal melatih SelSSM-3L" });
    } finally {
      setBusy(false);
    }
  };

  const handleLmComplete = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "ssm_lm_complete", text: lmPrompt.trim(), maxNew: 8 }),
      });
      const data = (await res.json()) as SsmLmCompleteResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Gagal menyelesaikan kalimat");
      setLmComplete(data);
      await onRefresh();
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan SelSSM-3L" });
    } finally {
      setBusy(false);
    }
  };

  const handleTitansTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "titans_test" }),
      });
      const data = (await res.json()) as TitansTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji Titans 64-turn gagal");
      setTitansResult(data);
      setMsg({
        kind: "ok",
        text: `R32A Titans 64-Turn: Recall=${data.recall64TPct.toFixed(1)}%, Koreksi=${data.correctionOverwritePct.toFixed(1)}%, Nuansa=${data.nuanceAccPct.toFixed(1)}% (${data.usPerTurn.toFixed(2)} µs/turn)`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R32A" });
    } finally {
      setBusy(false);
    }
  };

  const handleAnalogyTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "analogy_test" }),
      });
      const data = (await res.json()) as AnalogyTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R32B analogi gagal");
      setAnalogyTestResult(data);
      setMsg({
        kind: "ok",
        text: `R32B Analogi FHRR + DMN: Analogy=${data.analogyAccPct.toFixed(1)}%, Novelty=${data.novelBlendPct.toFixed(1)}%, Coherent=${data.coherentBlendPct.toFixed(1)}% (${data.usPerAnalogy.toFixed(2)} µs)`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R32B" });
    } finally {
      setBusy(false);
    }
  };

  const handleTheoryTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "theory_test" }),
      });
      const data = (await res.json()) as TheoryTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R32C teori Popperian gagal");
      setTheoryTestResult(data);
      setMsg({
        kind: "ok",
        text: `R32C Teori Episodik: DAG F1=${data.causalDagF1Pct.toFixed(1)}%, Abduksi=${data.disjointAbductionPct.toFixed(1)}%, Revisi Popper=${data.popperRevisionPct.toFixed(1)}% (splits=${data.splitsTriggered})`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R32C" });
    } finally {
      setBusy(false);
    }
  };

  const handleMorphemeTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "morpheme_test" }),
      });
      const data = (await res.json()) as MorphemeTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R32D morfemik & 3-kolom gagal");
      setMorphemeTestResult(data);
      setMsg({
        kind: "ok",
        text: `R32D Morfemik + 3-Kolom: Stem=${data.oovStemAccPct.toFixed(1)}%, Role=${data.oovRoleAccPct.toFixed(1)}%, Konsensus=${data.threeColConsensusPct.toFixed(1)}% (mono=${data.monoOccAccPct.toFixed(1)}%)`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R32D" });
    } finally {
      setBusy(false);
    }
  };

  const handleAnalogySolve = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!anA.trim() || !anB.trim() || !anC.trim()) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "analogy_solve", a: anA.trim(), b: anB.trim(), c: anC.trim() }),
      });
      const data = (await res.json()) as AnalogySolveResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Analogi gagal");
      setAnalogyResult(data);
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menyelesaikan analogi" });
    } finally {
      setBusy(false);
    }
  };

  const handleCreativeBlend = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!blendA.trim() || !blendB.trim()) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "creative_blend", seedA: blendA.trim(), seedB: blendB.trim() }),
      });
      const data = (await res.json()) as CreativeBlendResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Sintesis kreatif gagal");
      setBlendResult(data);
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan DMN blend" });
    } finally {
      setBusy(false);
    }
  };

  const handleAbduceObserve = async (e: React.FormEvent) => {
    e.preventDefault();
    const present = obsPresent.split(",").map((s) => s.trim()).filter(Boolean);
    const absent = obsAbsent.split(",").map((s) => s.trim()).filter(Boolean);
    if (present.length === 0 && absent.length === 0) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          op: "abduce_observe",
          present,
          absent,
          queryTarget: obsTarget.trim(),
        }),
      });
      const data = (await res.json()) as AbduceObserveResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Observasi & abduksi teori gagal");
      setAbduceResult(data);
      await onRefresh();
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal mencatat episode teori" });
    } finally {
      setBusy(false);
    }
  };

  const handleHierPcTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "hierpc_kuramoto_test" }),
      });
      const data = (await res.json()) as HierPcKuramotoTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R33A gagal");
      setHierPcResult(data);
      setMsg({
        kind: "ok",
        text: `R33A HierPC+AGMP+Kuramoto: Retensi=${data.retentionPct.toFixed(1)}%, R_coh=${data.kuramotoCoherentR.toFixed(3)} vs R_chi=${data.kuramotoChimericR.toFixed(3)}`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R33A" });
    } finally {
      setBusy(false);
    }
  };

  const handleBgCanTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "bg_can_test" }),
      });
      const data = (await res.json()) as BgCanTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R33B gagal");
      setBgCanResult(data);
      setMsg({
        kind: "ok",
        text: `R33B BG+5-HT+CAN(${data.mapSize}×${data.mapSize}): CAN Err=${data.canMeanError.toFixed(3)}, Go=${data.bgGo.toFixed(2)}, γ=${data.fiveHtHorizon.toFixed(3)}`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R33B" });
    } finally {
      setBusy(false);
    }
  };

  const handleDoCalculusTest = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "do_calculus_test" }),
      });
      const data = (await res.json()) as DoCalculusTestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R33E gagal");
      setDoCalcResult(data);
      setMsg({
        kind: "ok",
        text: `R33E Do-Calculus: P(obs|X=1)=${data.pObsTrue.toFixed(2)} vs P(do(X=1))=${data.pDoTrue.toFixed(2)}, ACE=${data.ace.toFixed(3)}, Simpson=${data.simpsonReversed ? "TERDETEKSI" : "normal"}`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji R33E" });
    } finally {
      setBusy(false);
    }
  };

  const handleTitans128Test = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "titans128_test" }),
      });
      const data = (await res.json()) as Titans128TestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R33D Titans-128T gagal");
      setTitans128Result(data);
      setMsg({
        kind: "ok",
        text: `R33D Titans 128-Turn (${data.entities} ent): Recall=${data.recall128TPct.toFixed(1)}%, Koreksi=${data.correctionOverwritePct.toFixed(1)}%, Nuansa=${data.nuanceAccPct.toFixed(1)}%`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji Titans 128T" });
    } finally {
      setBusy(false);
    }
  };

  const handleSelSsm3Test = async () => {
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "selssm3_test" }),
      });
      const data = (await res.json()) as SelSsm3TestResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Uji R33D SelSSM-3L gagal");
      setSelSsm3Result(data);
      setMsg({
        kind: "ok",
        text: `R33D SelSSM-${data.layers}L (${data.hiddenDim}h/${data.thoughtDim}t): Steer=${data.steerExactPct.toFixed(1)}%, AdjRep=${data.adjRepeatPct.toFixed(2)}%`,
      });
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan uji SelSSM-3L" });
    } finally {
      setBusy(false);
    }
  };

  const handleDoQuery = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!doX.trim() || !doY.trim()) return;
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ op: "do_query", x: doX.trim(), y: doY.trim(), xVal: doXVal }),
      });
      const data = (await res.json()) as DoQueryResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Kueri Pearl do() gagal");
      setDoQueryRes(data);
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan kueri Pearl do()" });
    } finally {
      setBusy(false);
    }
  };

  const handleCounterfactualQuery = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!cfPred.trim() || !cfTarget.trim()) return;
    const factualOn = cfOn.split(",").map((s) => s.trim()).filter(Boolean);
    const factualOff = cfOff.split(",").map((s) => s.trim()).filter(Boolean);
    setBusy(true);
    setMsg(null);
    try {
      const res = await fetch("/api/brain/reason", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          op: "counterfactual_query",
          factualOn,
          factualOff,
          doPred: cfPred.trim(),
          doVal: cfVal,
          target: cfTarget.trim(),
        }),
      });
      const data = (await res.json()) as CounterfactualQueryResponse;
      if (!res.ok || !data.ok) throw new Error(data.error || "Kueri kontrafaktual gagal");
      setCfRes(data);
    } catch (err) {
      setMsg({ kind: "err", text: err instanceof Error ? err.message : "Gagal menjalankan kueri kontrafaktual" });
    } finally {
      setBusy(false);
    }
  };

  const handleClear = async () => {
    const data = await postReason({ op: "clear_knowledge" });
    if (data) {
      setLastQuery(null);
      setKbResult(null);
      setAbduceResult(null);
      setAnalogyResult(null);
      setBlendResult(null);
      setDoQueryRes(null);
      setCfRes(null);
      setMsg({ kind: "ok", text: "Aturan, fakta, episode teori, SDM-2048, INT8 Microcortex, Ternary, INT4 Bank, dan SelectiveSSM dikosongkan." });
    }
  };

  return (
    <div className="space-y-6">
      {/* Architecture & Budget Strip */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <div className="flex flex-wrap items-baseline justify-between gap-4">
          <div>
            <h2 className="text-sm font-semibold text-slate-900">
              Arsitektur {arch?.version ?? "LIVEBR14"} — 100% Lokal Non-Transformer ({arch?.simdArch ?? "SIMD"})
            </h2>
            <p className="mt-0.5 text-xs text-slate-500">
              {arch?.totalNeurons ? `${arch.totalNeurons.toLocaleString("id-ID")} neuron nyata` : "1.057.939 neuron nyata"} ·{" "}
              {arch?.totalSynapses ? `${(arch.totalSynapses / 1_000_000).toFixed(2)} juta sinaps` : "146+ juta sinaps"} · HierPC Z1-Z2-Z3 + Kuramoto + Astrocyte AGMP + BG/5-HT/CAN-20 + Pearl Do-Calculus + Titans-24 & SelSSM-3L.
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
            <div className="font-sans text-slate-500">HierPC Z1-Z2-Z3</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {arch?.z1Dim ?? 640}·{arch?.z2Dim ?? 160}·{arch?.z3Dim ?? 96}
            </div>
          </div>
          <div>
            <div className="font-sans text-slate-500">DrDAM + Dendrit</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              H={arch?.hDim ?? 2048} · B{arch?.activeBranch ?? 0}/{arch?.dendriteBranches ?? 4}
            </div>
          </div>
          <div>
            <div className="font-sans text-slate-500">INT8 Micro</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem?.microcortexStored ?? 0}/{(mem?.microcortexCap ?? 262144).toLocaleString("id-ID")}
            </div>
            <div className="text-[10px] text-slate-500">q={mem?.microcortexQueries ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">Ternary 2b</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem?.ternaryStored ?? 0}/{(mem?.ternaryCap ?? 524288).toLocaleString("id-ID")}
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
              {((mem?.ssmBytes ?? 33792) / 1024).toFixed(1)} KB
            </div>
            <div className="text-[10px] text-slate-500">step={mem?.ssmSteps ?? 0}</div>
          </div>
          <div>
            <div className="font-sans text-slate-500">SDM-{mem?.sdmSlots ?? 2048}</div>
            <div className="mt-0.5 font-semibold text-slate-900">
              {mem ? `${mem.activeSlots}/${mem.sdmSlots}` : "0/2048"}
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
            Aturan ditulis ke graf kausal, slot FHRR ber-permutasi kedalaman, dan bank SDM-2048 yang juga di-query balik saat penalaran. Gunakan <span className="font-mono text-slate-700">itu</span> / <span className="font-mono text-slate-700">tadi</span> untuk merujuk entitas terakhir ({reasoning?.anaphoraRef ? <span className="font-mono font-semibold text-slate-900">{reasoning.anaphoraRef}</span> : "belum ada"}).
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
                  Uji Langsung Memori Sparse Delta (SDM-{mem?.sdmSlots ?? 2048})
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Menguji penulisan asosiatif O(1) (32 MB), pemanggilan kembali Recall@1, dan penimpaan nilai (overwrite) langsung pada mesin C++ tanpa Transformer.
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={sdmItems}
                  onChange={(e) => setSdmItems(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="512">512 item</option>
                  <option value="1024">1024 item</option>
                  <option value="2048">2048 item</option>
                  <option value="4096">4096 item</option>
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
                  {mem?.activeSlots ?? 0} / {mem?.sdmSlots ?? 2048}
                </div>
              </div>
              <div>
                <div className="font-sans text-slate-500">Ukuran SDM</div>
                <div className="mt-0.5 font-semibold text-slate-900">
                  {((mem?.sdmBytes ?? 33554432) / (1024 * 1024)).toFixed(2)} MB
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
                    {sdmResult.activeSlots} / {mem?.sdmSlots ?? 2048}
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
                  Uji INT8 Microcolumn Cortex ({(arch?.microcortexNeurons ?? 262144).toLocaleString("id-ID")} Neuron Nyata)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  1.024 mikrokolom × 256 neuron INT8 × 128 dimensi (33,69 juta sinaps dalam 33,63 MB RAM). Menulis engram nyata dengan kuantisasi baris &amp; pencarian cepat probe-24.
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={mcItems}
                  onChange={(e) => setMcItems(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="10000">10.000 pola</option>
                  <option value="25000">25.000 pola</option>
                  <option value="50000">50.000 pola</option>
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
                  Uji 2-Bit Ternary Bitplane Cortex ({(arch?.ternaryNeurons ?? 524288).toLocaleString("id-ID")} Neuron Nyata)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Kernel bit-sliced <span className="font-mono">POPCOUNT</span> portabel (1.024×512 neuron), 67,24 juta sinaps dalam 17,03 MB RAM, terhubung closed-loop ke aksi &amp; familiaritas episodik.
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={tcItems}
                  onChange={(e) => setTcItems(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="15000">15.000 pola</option>
                  <option value="50000">50.000 pola</option>
                  <option value="75000">75.000 pola</option>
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
                  Bank Pengetahuan Offline INT4 ({(arch?.int4Neurons ?? 262144).toLocaleString("id-ID")} Neuron · 18,3 MB)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Simpan &amp; cari pasangan konsep → penjelasan 100% lokal (char n-gram + token bag ke INT4 packed + SDM-2048 + SelectiveSSM).
                </p>
              </div>
              <div className="flex items-center gap-2">
                <select
                  value={int4Items}
                  onChange={(e) => setInt4Items(e.target.value)}
                  className="rounded-md border border-slate-300 px-2.5 py-1.5 font-mono text-xs"
                >
                  <option value="10000">10.000 pola</option>
                  <option value="25000">25.000 pola</option>
                  <option value="50000">50.000 pola</option>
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
                      <span className="font-semibold text-slate-900">
                        {kbResult.key}
                        {kbResult.morphedStem ? (
                          <span className="ml-2 font-normal text-cyan-700">[akar morfem: {kbResult.morphedStem}]</span>
                        ) : null}
                      </span>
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

          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <MessageSquare className="h-4 w-4 text-cyan-600" />
                  Broca-Wernicke (Pikiran → Kata per Kata) &amp; SelSSM-3L
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Dense D={state.brocaWernicke?.thoughtDims ?? 512} FHRR ({state.brocaWernicke?.roles ?? 8} peran kortikal) · leksikon {state.brocaWernicke?.lexiconSize ?? 0} kata · LM vocab {state.brocaWernicke?.lmVocabSize ?? 0} ({state.brocaWernicke?.lmSeqsTrained ?? 0} seq) · Titans {state.brocaWernicke?.titansTurns ?? 0} turn ({state.brocaWernicke?.titansSlots ?? 0}/{state.brocaWernicke?.titansMaxSlots ?? 24} slot, nuansa={state.brocaWernicke?.titansLastNuance ?? "factual"}) · Konseptual {state.brocaWernicke?.conceptualizerUpdates ?? 0}x ({((state.brocaWernicke?.conceptualizerAccEma ?? 0) * 100).toFixed(1)}%).
                </p>
              </div>
              <div className="flex flex-wrap items-center gap-2">
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleThoughtSpeakTest()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji OOV+Slip
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleNeuralConceptTest()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji Konseptual
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleLmCoherenceTest()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji Koherensi LM
                </button>
                <select
                  value={bmEta}
                  onChange={(e) => setBmEta(e.target.value)}
                  className="rounded-md border border-slate-300 px-2 py-1.5 font-mono text-xs"
                >
                  <option value="0.7">η=0.7</option>
                  <option value="1.2">η=1.2</option>
                  <option value="1.6">η=1.6</option>
                </select>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleBrocaMonitorTest()}
                  className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Uji Monitor
                </button>
              </div>
            </div>

            <form onSubmit={handleThinkSpeak} className="mt-4 flex items-center gap-2 border-t border-slate-100 pt-4">
              <input
                value={thinkPrompt}
                onChange={(e) => setThinkPrompt(e.target.value)}
                placeholder="Kosongkan utk pikiran tubuh saat ini, atau ketik mis. 'tumbuhan cahaya matahari' / typo 'bahayaa'..."
                className="flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
              />
              <button
                type="submit"
                disabled={busy}
                className="rounded-md bg-cyan-700 px-3.5 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
              >
                Berpikir &amp; Ucap
              </button>
            </form>

            {thinkResult && (
              <div className="mt-3 rounded-md border border-cyan-200 bg-cyan-50/50 p-3 text-xs">
                <div className="flex flex-wrap items-center justify-between gap-2 font-mono text-[11px] text-slate-600">
                  <span>
                    intent={thinkResult.intent ?? state.brocaWernicke?.lastIntent ?? "-"} · sumber={thinkResult.source} · fid={thinkResult.minFid.toFixed(2)} · res={thinkResult.residual.toFixed(2)} · repair={thinkResult.repairs}
                  </span>
                  {thinkResult.abstained && <span className="font-semibold text-amber-700">ragu/ditahan</span>}
                </div>
                <p className="mt-1.5 text-sm font-medium text-slate-900">“{thinkResult.text || "(tidak yakin — abstain)"}”</p>
                <div className="mt-1 font-mono text-[10px] text-slate-500">{thinkResult.roles}</div>
                {thinkResult.kbKey && (
                  <div className="mt-1.5 border-t border-cyan-200/70 pt-1.5 text-[11px] text-slate-700">
                    Memori INT4 ({thinkResult.kbKey}, sim={thinkResult.kbSim.toFixed(2)}): {thinkResult.kbValue}
                  </div>
                )}
              </div>
            )}

            <div className="mt-4 grid grid-cols-1 gap-2 border-t border-slate-100 pt-4 sm:grid-cols-2">
              <form onSubmit={handleLmTrain} className="flex items-center gap-2">
                <input
                  value={lmTrainText}
                  onChange={(e) => setLmTrainText(e.target.value)}
                  placeholder="Latih SelSSM-3L kalimat bebas..."
                  className="flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                />
                <button
                  type="submit"
                  disabled={busy || !lmTrainText.trim()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Latih
                </button>
              </form>
              <form onSubmit={handleLmComplete} className="flex items-center gap-2">
                <input
                  value={lmPrompt}
                  onChange={(e) => setLmPrompt(e.target.value)}
                  placeholder="Awalan utk dilanjutkan SelSSM-3L..."
                  className="flex-1 rounded-md border border-slate-300 px-3 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                />
                <button
                  type="submit"
                  disabled={busy}
                  className="rounded-md border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-800 hover:bg-slate-50 disabled:opacity-50"
                >
                  Lanjut
                </button>
              </form>
            </div>

            {lmComplete && (
              <div className="mt-2.5 rounded-md border border-slate-200 bg-slate-50 p-2.5 font-mono text-[11px] text-slate-700">
                <span className="text-slate-500">{lmComplete.prompt} →</span>{" "}
                <span className="font-semibold text-slate-900">{lmComplete.completion || "(vocab belum cukup)"}</span>{" "}
                <span className="text-slate-500">(p={lmComplete.topProb.toFixed(2)})</span>
              </div>
            )}

            {(tsResult || bmResult || ncResult || lmCohResult) && (
              <div className="mt-3 grid grid-cols-1 gap-3 sm:grid-cols-2 font-mono text-xs tabular-nums">
                {tsResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">Zero-Shot OOV + Slip Self-Repair</div>
                    <div className="mt-1 text-sm font-bold text-emerald-700">
                      EM {tsResult.zeroShotEmPct.toFixed(1)}% · SemOK {tsResult.slipSemOkPct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      {tsResult.usPerToken.toFixed(2)} µs/tok · maxRes={tsResult.maxResidual.toFixed(2)}
                    </div>
                    <div className="mt-1 text-[10px] text-slate-700">“{tsResult.sampleRepair}”</div>
                  </div>
                )}
                {bmResult && (
                  <div className="rounded-md border border-cyan-200 bg-cyan-50/50 p-3">
                    <div className="font-sans text-slate-600">Self-Monitor Ablasi (η={bmResult.eta.toFixed(2)})</div>
                    <div className="mt-1 text-sm font-bold text-slate-900">
                      Halusinasi: {bmResult.noMonHallucPct.toFixed(1)}% → {bmResult.monHallucPct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Exact={bmResult.monExactPct.toFixed(1)}% · Abstain={bmResult.monAbstainPct.toFixed(1)}%
                    </div>
                  </div>
                )}
                {ncResult && (
                  <div className="rounded-md border border-emerald-200 bg-emerald-50/50 p-3">
                    <div className="font-sans text-slate-600">Dendritic NMDA + DFA + Astro AGMP</div>
                    <div className="mt-1 text-sm font-bold text-emerald-800">
                      Pre {ncResult.preMeanFacetPct.toFixed(1)}% → Post {ncResult.postMeanFacetPct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      ActionAcc={ncResult.actionAccPct.toFixed(1)}% · {ncResult.updates} upd · {(ncResult.stateBytes / 1024).toFixed(1)} KB
                    </div>
                  </div>
                )}
                {lmCohResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">Thought-Cond SelSSM-3L + ALIF</div>
                    <div className="mt-1 text-sm font-bold text-slate-900">
                      AmbigSteer {lmCohResult.ambigSteerExactPct.toFixed(1)}% · AdjRep {lmCohResult.adjRepeatPct.toFixed(2)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      LM Vocab={lmCohResult.vocabSize} (prefix ambiguity + refraktori leksikal)
                    </div>
                  </div>
                )}
              </div>
            )}
          </section>

          {/* R33A-R33E Lab Breakthroughs (250 MB Cap) */}
          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <FlaskConical className="h-4 w-4 text-cyan-600" />
                  Terobosan Lab R33A–R33E (HierPC Z3 · Kuramoto · BG/CAN-20 · Do-Calculus · Titans-128T · SelSSM-3L)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Uji langsung terobosan lintas-ilmu skala 250 MB (&gt;1,05 juta neuron nyata) tanpa Transformer atau template.
                </p>
              </div>
              <div className="flex flex-wrap items-center gap-2">
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleHierPcTest()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji R33A HierPC+AGMP
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleBgCanTest()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji R33B BG+CAN20
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleDoCalculusTest()}
                  className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Uji R33E Do-Calculus
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleTitans128Test()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji R33D Titans-128T
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleSelSsm3Test()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji R33D SelSSM-3L
                </button>
              </div>
            </div>

            {(hierPcResult || bgCanResult || doCalcResult || titans128Result || selSsm3Result) && (
              <div className="mt-4 grid grid-cols-1 gap-3 sm:grid-cols-2 font-mono text-xs tabular-nums">
                {hierPcResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">R33A · HierPC Z3 + Astrocyte AGMP + Kuramoto</div>
                    <div className="mt-1 text-sm font-bold text-emerald-700">
                      Retensi {hierPcResult.retentionPct.toFixed(1)}% · R_coh={hierPcResult.kuramotoCoherentR.toFixed(3)} / R_chi={hierPcResult.kuramotoChimericR.toFixed(3)}
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      MSE {hierPcResult.msePre.toFixed(4)} → {hierPcResult.msePost.toFixed(4)} · AstroCa={hierPcResult.astroMean.toFixed(3)} · {hierPcResult.msElapsed.toFixed(1)} ms
                    </div>
                  </div>
                )}
                {bgCanResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">R33B · BG Go/NoGo + 5-HT + CAN {bgCanResult.mapSize}×{bgCanResult.mapSize}</div>
                    <div className="mt-1 text-sm font-bold text-cyan-800">
                      CAN Drift {bgCanResult.canMeanError.toFixed(3)} · γ={bgCanResult.fiveHtHorizon.toFixed(3)}
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Go={bgCanResult.bgGo.toFixed(2)} · NoGo={bgCanResult.bgNoGo.toFixed(2)} · {bgCanResult.msElapsed.toFixed(1)} ms
                    </div>
                  </div>
                )}
                {doCalcResult && (
                  <div className="rounded-md border border-cyan-200 bg-cyan-50/50 p-3">
                    <div className="font-sans text-slate-600">R33E · Pearl Simpson Paradox &amp; Backdoor do(X)</div>
                    <div className="mt-1 text-sm font-bold text-cyan-900">
                      P(obs)={doCalcResult.pObsTrue.toFixed(2)}→P(do)={doCalcResult.pDoTrue.toFixed(2)} · ACE={doCalcResult.ace.toFixed(3)}
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Confounder={doCalcResult.detectedConfounder || "-"} · CF {doCalcResult.cfFactual.toFixed(2)}→{doCalcResult.cfCounterfactual.toFixed(2)} (Δ={doCalcResult.cfDelta.toFixed(2)})
                    </div>
                  </div>
                )}
                {titans128Result && (
                  <div className="rounded-md border border-emerald-200 bg-emerald-50/50 p-3">
                    <div className="font-sans text-slate-600">R33D · Titans 128-Turn ({titans128Result.entities} Entitas)</div>
                    <div className="mt-1 text-sm font-bold text-emerald-800">
                      Recall {titans128Result.recall128TPct.toFixed(1)}% · Koreksi {titans128Result.correctionOverwritePct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Nuansa={titans128Result.nuanceAccPct.toFixed(1)}% · {titans128Result.usPerTurn.toFixed(2)} µs/turn · {(titans128Result.stateBytes / 1024).toFixed(1)} KB
                    </div>
                  </div>
                )}
                {selSsm3Result && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3 sm:col-span-2">
                    <div className="font-sans text-slate-600">R33D · SelSSM-{selSsm3Result.layers}L (H={selSsm3Result.hiddenDim}, TD={selSsm3Result.thoughtDim}) + Adam</div>
                    <div className="mt-1 text-sm font-bold text-slate-900">
                      SteerExact {selSsm3Result.steerExactPct.toFixed(1)}% · AdjRepeat {selSsm3Result.adjRepeatPct.toFixed(2)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Vocab={selSsm3Result.vocabSize} · {(selSsm3Result.stateBytes / 1048576).toFixed(2)} MB (termasuk Adam state) · {selSsm3Result.msElapsed.toFixed(1)} ms
                    </div>
                  </div>
                )}
              </div>
            )}

            {/* Interactive Pearl do(X) & 3-Step Counterfactual Queries */}
            <div className="mt-4 grid grid-cols-1 gap-4 border-t border-slate-100 pt-4 sm:grid-cols-2">
              <form onSubmit={handleDoQuery} className="space-y-2">
                <div className="text-xs font-medium text-slate-700">
                  Kueri Intervensi Pearl P(Y | do(X)) &amp; Backdoor Adjustment
                </div>
                <div className="flex items-center gap-1.5">
                  <input
                    value={doX}
                    onChange={(e) => setDoX(e.target.value)}
                    placeholder="Intervensi X (mis. infeksi)"
                    className="flex-1 rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                  <select
                    value={doXVal ? "true" : "false"}
                    onChange={(e) => setDoXVal(e.target.value === "true")}
                    className="rounded border border-slate-300 px-2 py-1.5 font-mono text-xs"
                  >
                    <option value="true">do=1</option>
                    <option value="false">do=0</option>
                  </select>
                  <input
                    value={doY}
                    onChange={(e) => setDoY(e.target.value)}
                    placeholder="Target Y (mis. demam)"
                    className="flex-1 rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                </div>
                <button
                  type="submit"
                  disabled={busy || !doX.trim() || !doY.trim()}
                  className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Hitung do(X)
                </button>
                {doQueryRes && (
                  <div className="rounded border border-cyan-200 bg-cyan-50/50 p-2.5 font-mono text-[11px] text-slate-800">
                    P({doQueryRes.y}|{doQueryRes.x}={doQueryRes.xVal ? "1" : "0"})={doQueryRes.pObs.toFixed(3)} ·{" "}
                    <span className="font-semibold text-cyan-900">P(do)={doQueryRes.pDo.toFixed(3)}</span> · ACE={doQueryRes.ace.toFixed(3)}
                    {doQueryRes.confounders.length > 0 && (
                      <div className="text-[10px] text-slate-600">backdoor Z: {doQueryRes.confounders.join(", ")}</div>
                    )}
                  </div>
                )}
              </form>

              <form onSubmit={handleCounterfactualQuery} className="space-y-2">
                <div className="text-xs font-medium text-slate-700">
                  Kueri Kontrafaktual 3-Langkah (Abduksi → Intervensi → Prediksi)
                </div>
                <div className="grid grid-cols-2 gap-1.5">
                  <input
                    value={cfOn}
                    onChange={(e) => setCfOn(e.target.value)}
                    placeholder="Fakta aktif (mis. infeksi)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                  <input
                    value={cfOff}
                    onChange={(e) => setCfOff(e.target.value)}
                    placeholder="Fakta absen (mis. antipiretik)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                </div>
                <div className="flex items-center gap-1.5">
                  <input
                    value={cfPred}
                    onChange={(e) => setCfPred(e.target.value)}
                    placeholder="Ubah do(X)"
                    className="flex-1 rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                  <select
                    value={cfVal ? "true" : "false"}
                    onChange={(e) => setCfVal(e.target.value === "true")}
                    className="rounded border border-slate-300 px-2 py-1.5 font-mono text-xs"
                  >
                    <option value="true">=1</option>
                    <option value="false">=0</option>
                  </select>
                  <input
                    value={cfTarget}
                    onChange={(e) => setCfTarget(e.target.value)}
                    placeholder="Target Y"
                    className="flex-1 rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                </div>
                <button
                  type="submit"
                  disabled={busy || !cfPred.trim() || !cfTarget.trim()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji Kontrafaktual
                </button>
                {cfRes && (
                  <div className="rounded border border-slate-200 bg-slate-50 p-2.5 font-mono text-[11px] text-slate-800">
                    Faktual={cfRes.factualProb.toFixed(3)} → <span className="font-semibold text-cyan-800">Kontrafaktual={cfRes.counterfactualProb.toFixed(3)}</span> (Δ={cfRes.delta.toFixed(3)}, n={cfRes.matchedEpisodes})
                  </div>
                )}
              </form>
            </div>
          </section>

          {/* R32A-R32D Breakthroughs & Live Higher-Order Cognition */}
          <section className="rounded-lg border border-slate-200 bg-white p-5">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h3 className="flex items-center gap-2 text-sm font-semibold text-slate-900">
                  <FlaskConical className="h-4 w-4 text-cyan-600" />
                  Terobosan Lab R32A–R32D (Konteks Panjang, Analogi DMN, Teori Popperian, Morfemik)
                </h3>
                <p className="mt-0.5 text-xs text-slate-500">
                  Uji langsung empat terobosan kognitif skala-otak tanpa Transformer di dalam memori &lt; 250 MB.
                </p>
              </div>
              <div className="flex flex-wrap items-center gap-2">
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleTitansTest()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Uji R32A Titans
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleAnalogyTest()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji R32B Analogi
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleTheoryTest()}
                  className="rounded-md bg-slate-800 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-700 disabled:opacity-50"
                >
                  Uji R32C Teori
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={() => void handleMorphemeTest()}
                  className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Uji R32D Morfemik
                </button>
              </div>
            </div>

            {(titansResult || analogyTestResult || theoryTestResult || morphemeTestResult) && (
              <div className="mt-4 grid grid-cols-1 gap-3 sm:grid-cols-2 font-mono text-xs tabular-nums">
                {titansResult && (
                  <div className="rounded-md border border-cyan-200 bg-cyan-50/50 p-3">
                    <div className="font-sans text-slate-600">R32A · Titans 64-Turn + GNW Nuance</div>
                    <div className="mt-1 text-sm font-bold text-cyan-900">
                      Recall {titansResult.recall64TPct.toFixed(1)}% · Koreksi {titansResult.correctionOverwritePct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Nuansa={titansResult.nuanceAccPct.toFixed(1)}% · {titansResult.usPerTurn.toFixed(2)} µs/turn · {(titansResult.stateBytes / 1024).toFixed(1)} KB
                    </div>
                  </div>
                )}
                {analogyTestResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">R32B · FHRR Structure Analogy + DMN Blend</div>
                    <div className="mt-1 text-sm font-bold text-emerald-700">
                      Analogi {analogyTestResult.analogyAccPct.toFixed(1)}% · Coherent {analogyTestResult.coherentBlendPct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Novelty={analogyTestResult.novelBlendPct.toFixed(1)}% · {analogyTestResult.pairsTested} pairs · {analogyTestResult.usPerAnalogy.toFixed(2)} µs
                    </div>
                  </div>
                )}
                {theoryTestResult && (
                  <div className="rounded-md border border-slate-200 bg-slate-50 p-3">
                    <div className="font-sans text-slate-600">R32C · Episodic Causal + Popperian Split</div>
                    <div className="mt-1 text-sm font-bold text-slate-900">
                      DAG F1 {theoryTestResult.causalDagF1Pct.toFixed(1)}% · Revisi {theoryTestResult.popperRevisionPct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Disjoint Abduction={theoryTestResult.disjointAbductionPct.toFixed(1)}% · splits={theoryTestResult.splitsTriggered} · {theoryTestResult.msElapsed.toFixed(2)} ms
                    </div>
                  </div>
                )}
                {morphemeTestResult && (
                  <div className="rounded-md border border-emerald-200 bg-emerald-50/50 p-3">
                    <div className="font-sans text-slate-600">R32D · Indonesian Morphemic + 3-Col Voting</div>
                    <div className="mt-1 text-sm font-bold text-emerald-800">
                      OOV Stem {morphemeTestResult.oovStemAccPct.toFixed(1)}% · 3-Col {morphemeTestResult.threeColConsensusPct.toFixed(1)}%
                    </div>
                    <div className="mt-0.5 text-[10px] text-slate-600">
                      Role={morphemeTestResult.oovRoleAccPct.toFixed(1)}% · MonoOcc={morphemeTestResult.monoOccAccPct.toFixed(1)}% · {morphemeTestResult.usPerSample.toFixed(2)} µs
                    </div>
                  </div>
                )}
              </div>
            )}

            {/* Live Analogy + DMN Creative Blend */}
            <div className="mt-4 grid grid-cols-1 gap-4 border-t border-slate-100 pt-4 sm:grid-cols-2">
              <form onSubmit={handleAnalogySolve} className="space-y-2">
                <div className="flex items-center gap-1.5 text-xs font-medium text-slate-700">
                  <Compass className="h-3.5 w-3.5 text-cyan-600" />
                  Analogi Struktural FHRR (A : B :: C : ?)
                </div>
                <div className="grid grid-cols-3 gap-1.5">
                  <input
                    value={anA}
                    onChange={(e) => setAnA(e.target.value)}
                    placeholder="A (mis. jantung)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                  <input
                    value={anB}
                    onChange={(e) => setAnB(e.target.value)}
                    placeholder="B (mis. darah)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                  <input
                    value={anC}
                    onChange={(e) => setAnC(e.target.value)}
                    placeholder="C (mis. baterai)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                </div>
                <button
                  type="submit"
                  disabled={busy || !anA.trim() || !anB.trim() || !anC.trim()}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50"
                >
                  Pecahkan Analogi
                </button>
                {analogyResult && (
                  <div className="rounded border border-slate-200 bg-slate-50 p-2.5 text-xs font-mono">
                    {analogyResult.found ? (
                      <div>
                        <span className="font-semibold text-cyan-800">? = {analogyResult.answer}</span>{" "}
                        <span className="text-slate-500">
                          (skor={analogyResult.score.toFixed(3)}, ke-2={analogyResult.runnerUp || "-"})
                        </span>
                      </div>
                    ) : (
                      <span className="text-slate-500">Belum cukup relasi kausal aktif ({analogyResult.candidatesChecked} kandidat).</span>
                    )}
                  </div>
                )}
              </form>

              <form onSubmit={handleCreativeBlend} className="space-y-2">
                <div className="flex items-center gap-1.5 text-xs font-medium text-slate-700">
                  <Sparkles className="h-3.5 w-3.5 text-cyan-600" />
                  Sintesis Kreatif DMN → Salience → ECN
                </div>
                <div className="grid grid-cols-2 gap-1.5">
                  <input
                    value={blendA}
                    onChange={(e) => setBlendA(e.target.value)}
                    placeholder="Konsep A (mis. panas)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                  <input
                    value={blendB}
                    onChange={(e) => setBlendB(e.target.value)}
                    placeholder="Konsep B (mis. awan)"
                    className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none"
                  />
                </div>
                <button
                  type="submit"
                  disabled={busy || !blendA.trim() || !blendB.trim()}
                  className="rounded-md bg-cyan-700 px-3 py-1.5 text-xs font-medium text-white hover:bg-cyan-800 disabled:opacity-50"
                >
                  Sintesis Ide Baru
                </button>
                {blendResult && (
                  <div className="rounded border border-cyan-200 bg-cyan-50/50 p-2.5 text-xs">
                    {blendResult.found ? (
                      <>
                        <div className="font-medium text-slate-900">{blendResult.synthesis}</div>
                        <div className="mt-0.5 font-mono text-[10px] text-slate-600">
                          jembatan={blendResult.bridge} · nov={blendResult.novelty.toFixed(2)} · coh={blendResult.coherence.toFixed(2)}
                        </div>
                      </>
                    ) : (
                      <span className="text-slate-500">Belum ada jalur kausal yang dapat dijembatani secara koheren.</span>
                    )}
                  </div>
                )}
              </form>
            </div>

            {/* Live Episodic Theory Building & Popperian Falsification */}
            <div className="mt-4 border-t border-slate-100 pt-4">
              <div className="flex flex-wrap items-center justify-between gap-2 text-xs">
                <span className="font-medium text-slate-700">
                  Induksi Teori Episodik, Falsifikasi Popperian &amp; Abduksi Akar Masalah
                </span>
                <span className="font-mono text-[11px] text-slate-500 tabular-nums">
                  episode={reasoning?.theoryObservations ?? 0} · split={reasoning?.theorySplits ?? 0} · hukum={reasoning?.theoryLawCount ?? 0}
                </span>
              </div>
              <form onSubmit={handleAbduceObserve} className="mt-2 grid grid-cols-1 gap-2 sm:grid-cols-12">
                <input
                  value={obsPresent}
                  onChange={(e) => setObsPresent(e.target.value)}
                  placeholder="Hadir (koma, mis. infeksi, demam)"
                  className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none sm:col-span-4"
                />
                <input
                  value={obsAbsent}
                  onChange={(e) => setObsAbsent(e.target.value)}
                  placeholder="Absen (opsional, mis. antipiretik)"
                  className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none sm:col-span-4"
                />
                <input
                  value={obsTarget}
                  onChange={(e) => setObsTarget(e.target.value)}
                  placeholder="Abduksi akibat (mis. demam)"
                  className="rounded border border-slate-300 px-2.5 py-1.5 text-xs focus:border-cyan-600 focus:outline-none sm:col-span-2"
                />
                <button
                  type="submit"
                  disabled={busy || (!obsPresent.trim() && !obsAbsent.trim())}
                  className="rounded-md bg-slate-900 px-3 py-1.5 text-xs font-medium text-white hover:bg-slate-800 disabled:opacity-50 sm:col-span-2"
                >
                  Amati
                </button>
              </form>

              {abduceResult && (
                <div className="mt-2.5 rounded border border-slate-200 bg-slate-50 p-3 text-xs">
                  <div className="flex flex-wrap items-center justify-between gap-2 font-mono text-[11px] text-slate-600">
                    <span>
                      obs={abduceResult.observations} · newSplits={abduceResult.newSplits} · rules={abduceResult.ruleCount}
                    </span>
                    {abduceResult.abduced && (
                      <span className="font-semibold text-emerald-700">
                        akar terabduksi: {abduceResult.abduced} ({abduceResult.abductionScore.toFixed(2)})
                      </span>
                    )}
                  </div>
                  {abduceResult.abductionNote && (
                    <div className="mt-1 text-slate-700">
                      {abduceResult.abductionNote}
                      {abduceResult.abductionPath.length > 0 && ` [${abduceResult.abductionPath.join(" → ")}]`}
                    </div>
                  )}
                </div>
              )}

              {(reasoning?.theoryLaws?.length ?? 0) > 0 && (
                <div className="mt-2.5 max-h-40 space-y-1 overflow-y-auto font-mono text-[11px] tabular-nums">
                  {reasoning?.theoryLaws?.map((law, i) => (
                    <div
                      key={`${law.ante}-${law.cons}-${i}`}
                      className="flex flex-wrap items-center justify-between gap-2 rounded border border-slate-100 bg-slate-50 px-2.5 py-1 text-slate-700"
                    >
                      <span>
                        {law.ante} → {law.cons}
                        {law.hasSplit && (
                          <span className="ml-2 text-cyan-700">
                            [split oleh {law.confounder}: +{law.condPosProb.toFixed(2)} / ¬{law.condNegProb.toFixed(2)}]
                          </span>
                        )}
                      </span>
                      <span className="text-slate-500">
                        conf={law.nominalConf.toFixed(2)} · n={law.support}
                      </span>
                    </div>
                  ))}
                </div>
              )}
            </div>
          </section>
        </div>
      </div>
    </div>
  );
}
