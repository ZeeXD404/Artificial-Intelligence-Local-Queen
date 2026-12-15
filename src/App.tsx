import { useCallback, useEffect, useState } from "react";
import { Cpu, Database, Menu, RefreshCw, Terminal, X } from "lucide-react";
import { ConsoleView } from "./components/ConsoleView";
import { CoreView } from "./components/CoreView";
import { MemoryView } from "./components/MemoryView";
import type {
  ChatResponse,
  ConsolidateResponse,
  ConversationTurn,
  EngineStats,
  TokenizeResponse,
  WorkspaceTab,
} from "./types";
import { formatBytes } from "./types";

const NAV_ITEMS: Array<{
  id: WorkspaceTab;
  label: string;
  description: string;
  icon: typeof Terminal;
}> = [
  {
    id: "console",
    label: "Inference Console",
    description: "Prompt, Holo trace, HoloSSM stream",
    icon: Terminal,
  },
  {
    id: "memory",
    label: "Holo Memory",
    description: "Upsert, unlearn & inspect facts",
    icon: Database,
  },
  {
    id: "core",
    label: "Core & BPE",
    description: "Tokenizer, RAM & training",
    icon: Cpu,
  },
];

export function App() {
  const [tab, setTab] = useState<WorkspaceTab>("console");
  const [sidebarOpen, setSidebarOpen] = useState(false);
  const [stats, setStats] = useState<EngineStats | null>(null);
  const [turns, setTurns] = useState<ConversationTurn[]>([]);
  const [chatLoading, setChatLoading] = useState(false);
  const [busyAction, setBusyAction] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const loadStats = useCallback(async () => {
    try {
      const res = await fetch("/api/stats");
      const data = (await res.json()) as EngineStats & { error?: string };
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Failed to load engine stats");
      }
      setStats(data);
      setError(null);
    } catch (err) {
      setError(err instanceof Error ? err.message : "Failed to reach local engine");
    }
  }, []);

  useEffect(() => {
    void loadStats();
  }, [loadStats]);

  const handleSubmitPrompt = async (
    prompt: string,
    params: { temperature: number; topK: number; maxTokens: number; maxHops: number }
  ) => {
    setChatLoading(true);
    setError(null);
    try {
      const res = await fetch("/api/chat", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ prompt, ...params }),
      });
      const data = (await res.json()) as ChatResponse;
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Inference request failed");
      }
      const turn: ConversationTurn = {
        id: `${Date.now()}-${Math.random().toString(36).slice(2, 7)}`,
        prompt,
        params,
        response: data,
        timestamp: new Date().toLocaleTimeString([], {
          hour: "2-digit",
          minute: "2-digit",
          second: "2-digit",
        }),
      };
      setTurns((prev) => [turn, ...prev]);
      void loadStats();
    } catch (err) {
      setError(err instanceof Error ? err.message : "Inference failed");
    } finally {
      setChatLoading(false);
    }
  };

  const handleIngest = async (payload: {
    subject: string;
    relation: string;
    object: string;
    adapt: boolean;
  }) => {
    setBusyAction(true);
    setError(null);
    try {
      const res = await fetch("/api/ingest", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(payload),
      });
      const data = (await res.json()) as { ok: boolean; error?: string };
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Failed to bind fact");
      }
      await loadStats();
    } catch (err) {
      setError(err instanceof Error ? err.message : "Ingest failed");
    } finally {
      setBusyAction(false);
    }
  };

  const handleConsolidate = async (text: string): Promise<ConsolidateResponse> => {
    setBusyAction(true);
    setError(null);
    try {
      const res = await fetch("/api/consolidate", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ text }),
      });
      const data = (await res.json()) as ConsolidateResponse;
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "SWR consolidation failed");
      }
      await loadStats();
      return data;
    } catch (err) {
      const msg = err instanceof Error ? err.message : "SWR consolidation failed";
      setError(msg);
      return { ok: false, error: msg };
    } finally {
      setBusyAction(false);
    }
  };

  const handleDeleteFact = async (id: number) => {
    setBusyAction(true);
    setError(null);
    try {
      const res = await fetch(`/api/facts/${id}`, { method: "DELETE" });
      const data = (await res.json()) as { ok: boolean; error?: string };
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Failed to unlearn fact");
      }
      await loadStats();
    } catch (err) {
      setError(err instanceof Error ? err.message : "Delete failed");
    } finally {
      setBusyAction(false);
    }
  };

  const handleTokenize = async (text: string): Promise<TokenizeResponse> => {
    const res = await fetch("/api/tokenize", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ text }),
    });
    const data = (await res.json()) as TokenizeResponse & { error?: string };
    if (!res.ok || !data.ok) {
      throw new Error(data.error || "Tokenization failed");
    }
    return data;
  };

  const handleRetrain = async (alpha: number) => {
    setBusyAction(true);
    setError(null);
    try {
      const res = await fetch("/api/retrain", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ alpha }),
      });
      const data = (await res.json()) as {
        ok: boolean;
        error?: string;
        trainLoss?: number;
        unseenPpl?: number;
        trainSec?: number;
        vocabSize?: number;
      };
      if (!res.ok || !data.ok) {
        throw new Error(data.error || "Retrain failed");
      }
      await loadStats();
      return data;
    } catch (err) {
      setError(err instanceof Error ? err.message : "Retrain failed");
      return { ok: false };
    } finally {
      setBusyAction(false);
    }
  };

  const activeNav = NAV_ITEMS.find((item) => item.id === tab) ?? NAV_ITEMS[0];

  return (
    <div className="flex min-h-screen bg-slate-50 text-slate-900">
      {/* Mobile overlay */}
      {sidebarOpen && (
        <div
          className="fixed inset-0 z-30 bg-slate-900/30 lg:hidden"
          onClick={() => setSidebarOpen(false)}
        />
      )}

      {/* Sidebar */}
      <aside
        className={`fixed inset-y-0 left-0 z-40 flex w-64 shrink-0 flex-col border-r border-slate-200 bg-white transition-transform lg:static lg:translate-x-0 ${
          sidebarOpen ? "translate-x-0" : "-translate-x-full"
        }`}
      >
        <div className="flex h-14 items-center justify-between border-b border-slate-200 px-5">
          <div>
            <div className="text-sm font-bold tracking-tight text-slate-900">
              SplitBrain Edge AI
            </div>
            <div className="text-[11px] text-slate-500">
              HoloSSM · ECC-PQ-Holo
            </div>
          </div>
          <button
            type="button"
            onClick={() => setSidebarOpen(false)}
            className="rounded p-1 text-slate-500 hover:bg-slate-100 lg:hidden"
          >
            <X className="h-4 w-4" />
          </button>
        </div>

        <nav className="flex flex-1 flex-col gap-1 p-3">
          {NAV_ITEMS.map((item) => {
            const Icon = item.icon;
            const selected = tab === item.id;
            return (
              <button
                key={item.id}
                type="button"
                onClick={() => {
                  setTab(item.id);
                  setSidebarOpen(false);
                }}
                className={`flex items-start gap-3 rounded-md px-3 py-2.5 text-left transition-colors ${
                  selected
                    ? "bg-slate-900 text-white"
                    : "text-slate-700 hover:bg-slate-100"
                }`}
              >
                <Icon
                  className={`mt-0.5 h-4 w-4 shrink-0 ${
                    selected ? "text-teal-300" : "text-slate-400"
                  }`}
                />
                <div>
                  <div className="text-xs font-semibold">{item.label}</div>
                  <div
                    className={`text-[11px] ${
                      selected ? "text-slate-300" : "text-slate-500"
                    }`}
                  >
                    {item.description}
                  </div>
                </div>
              </button>
            );
          })}
        </nav>

        <div className="border-t border-slate-200 p-4 text-xs text-slate-600">
          <div className="font-medium text-slate-900">Local C++ Runtime</div>
          <div className="mt-1.5 space-y-1 font-mono text-[11px]">
            <div className="flex justify-between">
              <span className="text-slate-500">HoloSSM Core</span>
              <span className="text-slate-900">
                {stats ? formatBytes(stats.totalModelBytes) : "—"}
              </span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">Holo Banks</span>
              <span className="text-slate-900">
                {stats ? formatBytes(stats.holoRamBytes) : "—"}
              </span>
            </div>
            <div className="flex justify-between">
              <span className="text-slate-500">BPE Vocab</span>
              <span className="text-slate-900">
                {stats ? `${stats.vocabSize} tokens` : "—"}
              </span>
            </div>
          </div>
        </div>
      </aside>

      {/* Main Column */}
      <div className="flex min-w-0 flex-1 flex-col">
        <header className="sticky top-0 z-20 flex h-14 items-center justify-between border-b border-slate-200 bg-white px-4 sm:px-6">
          <div className="flex items-center gap-3">
            <button
              type="button"
              onClick={() => setSidebarOpen(true)}
              className="rounded border border-slate-200 p-1.5 text-slate-600 hover:bg-slate-50 lg:hidden"
            >
              <Menu className="h-4 w-4" />
            </button>
            <h1 className="text-sm font-semibold text-slate-900">
              {activeNav.label}
            </h1>
            {stats && (
              <span className="hidden font-mono text-xs text-slate-500 sm:inline">
                {stats.activeFacts} facts · {stats.loopCount} timescales ·{" "}
                {stats.saturationPct.toFixed(2)}% peak bank
              </span>
            )}
          </div>

          <button
            type="button"
            onClick={() => void loadStats()}
            className="inline-flex items-center gap-1.5 rounded-md border border-slate-200 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 hover:bg-slate-50"
          >
            <RefreshCw className="h-3.5 w-3.5" />
            Sync Engine
          </button>
        </header>

        <main className="flex-1 p-4 sm:p-6">
          {tab === "console" && (
            <ConsoleView
              turns={turns}
              loading={chatLoading}
              error={error}
              onSubmitPrompt={handleSubmitPrompt}
              onClearTurns={() => setTurns([])}
            />
          )}
          {tab === "memory" && (
            <MemoryView
              stats={stats}
              busy={busyAction}
              onIngest={handleIngest}
              onConsolidate={handleConsolidate}
              onDelete={handleDeleteFact}
            />
          )}
          {tab === "core" && (
            <CoreView
              stats={stats}
              busy={busyAction}
              onTokenize={handleTokenize}
              onRetrain={handleRetrain}
            />
          )}
        </main>
      </div>
    </div>
  );
}

export default App;
