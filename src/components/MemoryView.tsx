import React, { useMemo, useState } from "react";
import { BookOpen, Plus, Search, Trash2 } from "lucide-react";
import type { ConsolidateResponse, EngineStats } from "../types";
import { formatBytes } from "../types";

interface MemoryViewProps {
  stats: EngineStats | null;
  busy: boolean;
  onIngest: (payload: {
    subject: string;
    relation: string;
    object: string;
    adapt: boolean;
  }) => Promise<void>;
  onConsolidate: (text: string) => Promise<ConsolidateResponse>;
  onDelete: (id: number) => Promise<void>;
}

export const MemoryView: React.FC<MemoryViewProps> = ({
  stats,
  busy,
  onIngest,
  onConsolidate,
  onDelete,
}) => {
  const [subject, setSubject] = useState("");
  const [relation, setRelation] = useState("");
  const [objectVal, setObjectVal] = useState("");
  const [adapt, setAdapt] = useState(true);
  const [rawStream, setRawStream] = useState("");
  const [filter, setFilter] = useState("");
  const [notice, setNotice] = useState<string | null>(null);

  const filteredFacts = useMemo(() => {
    const list = stats?.facts ?? [];
    const q = filter.trim().toLowerCase();
    if (!q) return list;
    return list.filter(
      (f) =>
        f.subject.toLowerCase().includes(q) ||
        f.relation.toLowerCase().includes(q) ||
        f.object.toLowerCase().includes(q)
    );
  }, [stats?.facts, filter]);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!subject.trim() || !relation.trim() || !objectVal.trim() || busy) return;
    setNotice(null);
    await onIngest({
      subject: subject.trim(),
      relation: relation.trim(),
      object: objectVal.trim(),
      adapt,
    });
    setNotice(
      `Bound "${subject.trim()} ${relation.trim()} ${objectVal.trim()}" into ECC-PQ-Holo.`
    );
    setSubject("");
    setRelation("");
    setObjectVal("");
  };

  const handleConsolidateSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    if (rawStream.trim().length < 12 || busy) return;
    setNotice(null);
    const res = await onConsolidate(rawStream.trim());
    if (res.ok) {
      setNotice(
        `SWR Sleep Consolidation extracted ${res.factsExtracted ?? 0} relational triples and replayed into ASKD weights in ${res.consolidateMs?.toFixed(0) ?? "?"} ms.`
      );
      setRawStream("");
    }
  };

  return (
    <div className="mx-auto flex w-full max-w-5xl flex-col gap-6">
      {/* Memory metrics strip */}
      <div className="grid grid-cols-2 gap-4 sm:grid-cols-4">
        <div className="rounded-lg border border-slate-200 bg-white p-4">
          <div className="text-xs font-medium text-slate-500">Active Facts</div>
          <div className="mt-1 font-mono text-2xl font-semibold text-slate-900">
            {stats?.activeFacts ?? 0}
          </div>
        </div>
        <div className="rounded-lg border border-slate-200 bg-white p-4">
          <div className="text-xs font-medium text-slate-500">
            Peak Bank Saturation
          </div>
          <div className="mt-1 font-mono text-2xl font-semibold text-slate-900">
            {(stats?.saturationPct ?? 0).toFixed(2)}%
          </div>
        </div>
        <div className="rounded-lg border border-slate-200 bg-white p-4">
          <div className="text-xs font-medium text-slate-500">
            Algebraic Unlearns
          </div>
          <div className="mt-1 font-mono text-2xl font-semibold text-slate-900">
            {stats?.unlearns ?? 0}
          </div>
        </div>
        <div className="rounded-lg border border-slate-200 bg-white p-4">
          <div className="text-xs font-medium text-slate-500">
            ECC-PQ-Holo RAM
          </div>
          <div className="mt-1 font-mono text-2xl font-semibold text-slate-900">
            {formatBytes(stats?.holoRamBytes ?? 0)}
          </div>
        </div>
      </div>

      {/* Dynamic Ingest / Update Form */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <h2 className="text-sm font-semibold text-slate-900">
          Teach or Update Relational Fact
        </h2>
        <p className="mt-0.5 text-xs text-slate-500">
          Re-using an existing Subject + Relation triggers exact -1 algebraic unlearning on the old value before binding the new int8 vector.
        </p>

        <form onSubmit={handleSubmit} className="mt-4 grid grid-cols-1 gap-3 sm:grid-cols-12">
          <input
            type="text"
            value={subject}
            onChange={(e) => setSubject(e.target.value)}
            placeholder="Subject (e.g. Project Orion)"
            className="rounded-md border border-slate-300 px-3 py-2 text-sm text-slate-900 placeholder:text-slate-400 focus:border-teal-700 focus:outline-none sm:col-span-4"
          />
          <input
            type="text"
            value={relation}
            onChange={(e) => setRelation(e.target.value)}
            placeholder="Relation (e.g. targets)"
            className="rounded-md border border-slate-300 px-3 py-2 text-sm text-slate-900 placeholder:text-slate-400 focus:border-teal-700 focus:outline-none sm:col-span-3"
          />
          <input
            type="text"
            value={objectVal}
            onChange={(e) => setObjectVal(e.target.value)}
            placeholder="Object (e.g. offline ARM edge devices)"
            className="rounded-md border border-slate-300 px-3 py-2 text-sm text-slate-900 placeholder:text-slate-400 focus:border-teal-700 focus:outline-none sm:col-span-5"
          />
          <div className="flex flex-wrap items-center justify-between gap-3 sm:col-span-12">
            <label className="inline-flex cursor-pointer items-center gap-2 text-xs text-slate-700">
              <input
                type="checkbox"
                checked={adapt}
                onChange={(e) => setAdapt(e.target.checked)}
                className="h-4 w-4 rounded border-slate-300 accent-teal-700"
              />
              Run incremental Cholesky Gram continual update (~200 ms) after binding
            </label>
            <button
              type="submit"
              disabled={busy || !subject.trim() || !relation.trim() || !objectVal.trim()}
              className="inline-flex items-center gap-1.5 rounded-md bg-slate-900 px-4 py-2 text-xs font-medium text-white hover:bg-slate-800 disabled:cursor-not-allowed disabled:opacity-50"
            >
              <Plus className="h-3.5 w-3.5" />
              {busy ? "Updating..." : "Bind to ECC-PQ-Holo"}
            </button>
          </div>
        </form>

        {notice && (
          <p className="mt-3 rounded-md border border-teal-200 bg-teal-50 px-3 py-2 text-xs text-teal-900">
            {notice}
          </p>
        )}
      </section>

      {/* SWR Sleep Consolidation: Raw Text -> Triple Extraction + Interleaved ASKD Replay */}
      <section className="rounded-lg border border-slate-200 bg-white p-5">
        <h2 className="text-sm font-semibold text-slate-900">
          SWR Sleep Consolidation (Open-Domain Text Stream)
        </h2>
        <p className="mt-0.5 text-xs text-slate-500">
          Paste raw notes or paragraphs in English or Indonesian. Extracts relational triples into DG-Krotov + ECC-PQ-Holo and replays with existing schemas into ASKD Ridge without catastrophic forgetting.
        </p>

        <form onSubmit={handleConsolidateSubmit} className="mt-4 flex flex-col gap-3">
          <textarea
            rows={3}
            value={rawStream}
            onChange={(e) => setRawStream(e.target.value)}
            placeholder="Example: Photosynthesis converts solar photons into chemical ATP glucose energy. Hippocampal sharp-wave ripples transfer episodic memories into neocortical semantic schemas."
            className="w-full rounded-md border border-slate-300 px-3 py-2 text-sm text-slate-900 placeholder:text-slate-400 focus:border-teal-700 focus:outline-none"
          />
          <div className="flex justify-end">
            <button
              type="submit"
              disabled={busy || rawStream.trim().length < 12}
              className="inline-flex items-center gap-1.5 rounded-md border border-slate-300 bg-slate-50 px-4 py-2 text-xs font-medium text-slate-800 hover:bg-slate-100 disabled:cursor-not-allowed disabled:opacity-50"
            >
              <BookOpen className="h-3.5 w-3.5" />
              {busy ? "Consolidating..." : "Run SWR Sleep Consolidation"}
            </button>
          </div>
        </form>
      </section>

      {/* Active Facts Table */}
      <section className="rounded-lg border border-slate-200 bg-white">
        <div className="flex flex-wrap items-center justify-between gap-3 border-b border-slate-200 px-5 py-3.5">
          <h2 className="text-sm font-semibold text-slate-900">
            Active Holographic Triples ({filteredFacts.length})
          </h2>
          <div className="relative w-full sm:w-64">
            <Search className="pointer-events-none absolute left-2.5 top-2.5 h-3.5 w-3.5 text-slate-400" />
            <input
              type="text"
              value={filter}
              onChange={(e) => setFilter(e.target.value)}
              placeholder="Filter subject, relation, object..."
              className="w-full rounded-md border border-slate-200 bg-slate-50 py-1.5 pl-8 pr-3 text-xs text-slate-900 placeholder:text-slate-400 focus:border-teal-700 focus:bg-white focus:outline-none"
            />
          </div>
        </div>

        <div className="overflow-x-auto">
          <table className="w-full text-left text-xs">
            <thead>
              <tr className="border-b border-slate-200 bg-slate-50/70 text-slate-500">
                <th className="px-5 py-2.5 font-medium">ID</th>
                <th className="px-4 py-2.5 font-medium">Subject</th>
                <th className="px-4 py-2.5 font-medium">Relation</th>
                <th className="px-4 py-2.5 font-medium">Object</th>
                <th className="px-5 py-2.5 text-right font-medium">Action</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-slate-100">
              {filteredFacts.map((fact) => (
                <tr key={fact.id} className="hover:bg-slate-50/70">
                  <td className="px-5 py-2.5 font-mono text-slate-400">
                    #{fact.id}
                  </td>
                  <td className="px-4 py-2.5 font-medium text-slate-900">
                    {fact.subject}
                  </td>
                  <td className="px-4 py-2.5 font-mono text-teal-800">
                    {fact.relation}
                  </td>
                  <td className="px-4 py-2.5 text-slate-700">{fact.object}</td>
                  <td className="px-5 py-2.5 text-right">
                    <button
                      type="button"
                      disabled={busy}
                      onClick={() => void onDelete(fact.id)}
                      title="Algebraically unlearn and deactivate"
                      className="inline-flex items-center gap-1 rounded border border-slate-200 px-2 py-1 text-[11px] font-medium text-slate-600 hover:border-red-200 hover:bg-red-50 hover:text-red-700 disabled:opacity-50"
                    >
                      <Trash2 className="h-3 w-3" />
                      Unlearn
                    </button>
                  </td>
                </tr>
              ))}
              {filteredFacts.length === 0 && (
                <tr>
                  <td
                    colSpan={5}
                    className="px-5 py-8 text-center text-xs text-slate-500"
                  >
                    No matching triples found.
                  </td>
                </tr>
              )}
            </tbody>
          </table>
        </div>
      </section>
    </div>
  );
};
