import express from "express";
import { spawn, spawnSync, type ChildProcessWithoutNullStreams } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import readline from "node:readline";

const PORT = 3000;
const ROOT_DIR = process.cwd();
const ENGINE_CPP = path.join(ROOT_DIR, "engine", "splitbrain.cpp");
const ENGINE_BIN = path.join(ROOT_DIR, "engine", "splitbrain");
const DATA_DIR = path.join(ROOT_DIR, "engine", "data");

type PendingItem = {
  payload: string;
  resolve: (data: Record<string, unknown>) => void;
  reject: (err: Error) => void;
};

class LivingBrainBridge {
  private proc: ChildProcessWithoutNullStreams | null = null;
  private ready = false;
  private starting: Promise<void> | null = null;
  private queue: PendingItem[] = [];
  private active: PendingItem | null = null;

  private resolveBinary(): string {
    const tmpBin = "/tmp/splitbrain-engine";
    if (fs.existsSync(ENGINE_BIN)) {
      try {
        fs.accessSync(ENGINE_BIN, fs.constants.X_OK);
        return ENGINE_BIN;
      } catch {
        try {
          fs.chmodSync(ENGINE_BIN, 0o755);
          fs.accessSync(ENGINE_BIN, fs.constants.X_OK);
          return ENGINE_BIN;
        } catch {
          // Fall back to copying or compiling in /tmp if app dir isn't chmod-able
        }
      }
      try {
        fs.copyFileSync(ENGINE_BIN, tmpBin);
        fs.chmodSync(tmpBin, 0o755);
        fs.accessSync(tmpBin, fs.constants.X_OK);
        return tmpBin;
      } catch {
        // Recompile to /tmp below
      }
    }

    let hasAvx2 = false;
    try {
      const cpuinfo = fs.readFileSync("/proc/cpuinfo", "utf8");
      hasAvx2 = /\bavx2\b/i.test(cpuinfo) && /\bfma\b/i.test(cpuinfo);
    } catch {
      hasAvx2 = false;
    }
    const baseFlags = hasAvx2
      ? ["-O3", "-mavx2", "-mfma", "-fopenmp", "-pthread", "-std=c++17"]
      : ["-O3", "-fopenmp", "-pthread", "-std=c++17"];

    const targets = [ENGINE_BIN, tmpBin];
    let lastErr = "";
    for (const target of targets) {
      const res = spawnSync(
        "g++",
        [...baseFlags, ENGINE_CPP, "-o", target],
        { cwd: ROOT_DIR, encoding: "utf8" }
      );
      if (res.status === 0) {
        try {
          fs.chmodSync(target, 0o755);
        } catch {
          // ignore
        }
        return target;
      }
      lastErr = res.stderr || res.stdout || "g++ failed";
    }
    throw new Error(`Failed to prepare engine binary: ${lastErr}`);
  }

  private resolveDataDir(): string {
    try {
      fs.mkdirSync(DATA_DIR, { recursive: true });
      fs.accessSync(DATA_DIR, fs.constants.W_OK);
      return DATA_DIR;
    } catch {
      const tmpData = "/tmp/splitbrain-data";
      fs.mkdirSync(tmpData, { recursive: true });
      if (fs.existsSync(DATA_DIR)) {
        for (const f of fs.readdirSync(DATA_DIR)) {
          const src = path.join(DATA_DIR, f);
          const dst = path.join(tmpData, f);
          if (!fs.existsSync(dst) && fs.statSync(src).isFile()) {
            fs.copyFileSync(src, dst);
          }
        }
      }
      return tmpData;
    }
  }

  private start(): Promise<void> {
    if (this.ready && this.proc) return Promise.resolve();
    if (this.starting) return this.starting;

    this.starting = new Promise<void>((resolve, reject) => {
      let binPath: string;
      let activeDataDir: string;
      try {
        binPath = this.resolveBinary();
        activeDataDir = this.resolveDataDir();
      } catch (err) {
        this.starting = null;
        reject(err instanceof Error ? err : new Error(String(err)));
        return;
      }

      const child = spawn(binPath, ["--serve", activeDataDir], {
        cwd: ROOT_DIR,
        stdio: ["pipe", "pipe", "pipe"],
      });
      this.proc = child;
      this.ready = false;

      const rl = readline.createInterface({ input: child.stdout });
      let bannerSeen = false;
      let settled = false;

      const failAll = (err: Error) => {
        rl.close();
        this.proc = null;
        this.ready = false;
        this.starting = null;
        if (!settled) {
          settled = true;
          reject(err);
        }
        if (this.active) {
          this.active.reject(err);
          this.active = null;
        }
        while (this.queue.length > 0) {
          const item = this.queue.shift();
          item?.reject(err);
        }
      };

      rl.on("line", (line) => {
        const trimmed = line.trim();
        if (!trimmed) return;

        if (!bannerSeen) {
          bannerSeen = true;
          this.ready = true;
          this.starting = null;
          if (!settled) {
            settled = true;
            resolve();
          }
          this.pump();
          return;
        }

        const current = this.active;
        this.active = null;
        if (current) {
          try {
            current.resolve(JSON.parse(trimmed) as Record<string, unknown>);
          } catch {
            current.reject(new Error(`Invalid JSON from engine: ${trimmed.slice(0, 120)}`));
          }
        }
        this.pump();
      });

      child.stderr.on("data", (chunk) => {
        const msg = chunk.toString().trim();
        if (msg) console.error(`[cortical-cpp] ${msg}`);
      });

      child.on("error", (err) => {
        failAll(err instanceof Error ? err : new Error(String(err)));
      });

      child.on("exit", (code) => {
        failAll(new Error(`Engine exited with code ${code ?? "null"}`));
      });
    });

    return this.starting;
  }

  private pump(): void {
    if (!this.ready || !this.proc || this.active || this.queue.length === 0) return;
    const next = this.queue.shift();
    if (!next) return;
    this.active = next;
    this.proc.stdin.write(`${next.payload}\n`);
  }

  async send(command: Record<string, unknown>): Promise<Record<string, unknown>> {
    await this.start();
    return new Promise<Record<string, unknown>>((resolve, reject) => {
      this.queue.push({
        payload: JSON.stringify(command),
        resolve,
        reject,
      });
      this.pump();
    });
  }
}

const bridge = new LivingBrainBridge();

const ALLOWED_WORLD_ACTIONS = new Set([
  "spawn_food",
  "spawn_hazard",
  "spawn_shelter",
  "toggle_invert_physics",
  "toggle_vision_occluded",
  "set_paused",
  "step_ticks",
  "trigger_swr_sleep",
  "reset_tabula_rasa",
]);

async function bootstrap() {
  const app = express();
  app.use(express.json({ limit: "1mb" }));

  app.get("/api/brain/state", async (_req, res) => {
    try {
      const data = await bridge.send({ cmd: "state" });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/brain/interact", async (req, res) => {
    try {
      const text = typeof req.body?.text === "string" ? req.body.text.trim().slice(0, 400) : "";
      const rawReward = Number(req.body?.rewardSignal ?? 0);
      const rewardSignal = Number.isFinite(rawReward) ? Math.max(-1, Math.min(1, rawReward)) : 0;
      const bindWords = req.body?.bindWords !== false && req.body?.bindWords !== 0;

      if (!text && Math.abs(rewardSignal) < 0.01) {
        res.status(400).json({ ok: false, error: "Provide caregiver speech or a neuromodulatory reward signal." });
        return;
      }

      const data = await bridge.send({
        cmd: "interact",
        text,
        rewardSignal,
        bindWords,
      });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/brain/world", async (req, res) => {
    try {
      const action = typeof req.body?.action === "string" ? req.body.action : "";
      if (!ALLOWED_WORLD_ACTIONS.has(action)) {
        res.status(400).json({ ok: false, error: "Invalid world_action" });
        return;
      }

      const payload: Record<string, unknown> = { cmd: "world_action", action };
      if (action === "spawn_food" || action === "spawn_hazard" || action === "spawn_shelter") {
        const x = Number(req.body?.x ?? 0);
        const y = Number(req.body?.y ?? 0);
        payload.x = Number.isFinite(x) ? Math.max(-0.95, Math.min(0.95, x)) : 0;
        payload.y = Number.isFinite(y) ? Math.max(-0.95, Math.min(0.95, y)) : 0;
        if (req.body?.isolate === true) {
          payload.isolate = true;
        }
      } else if (action === "step_ticks") {
        const ticks = Math.round(Number(req.body?.ticks ?? 1));
        payload.ticks = Number.isFinite(ticks) ? Math.max(1, Math.min(2000, ticks)) : 1;
      } else if (action === "trigger_swr_sleep") {
        const bursts = Math.round(Number(req.body?.bursts ?? 200));
        payload.bursts = Number.isFinite(bursts) ? Math.max(10, Math.min(800, bursts)) : 200;
      } else if (action === "set_paused") {
        payload.paused = Boolean(req.body?.paused);
      }

      const data = await bridge.send(payload);
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/brain/reason", async (req, res) => {
    try {
      const op = typeof req.body?.op === "string" ? req.body.op : "";
      if (op === "teach_rule") {
        const ante = typeof req.body?.ante === "string" ? req.body.ante.trim().slice(0, 80) : "";
        const cons = typeof req.body?.cons === "string" ? req.body.cons.trim().slice(0, 80) : "";
        if (!ante || !cons) {
          res.status(400).json({ ok: false, error: "Isi anteseden dan konsekuen aturan." });
          return;
        }
        const rawConf = Number(req.body?.conf ?? 0.9);
        const conf = Number.isFinite(rawConf) ? Math.max(0.05, Math.min(1, rawConf)) : 0.9;
        const data = await bridge.send({
          cmd: "reason_op",
          op,
          ante,
          cons,
          negated: req.body?.negated === true,
          conf,
        });
        res.json(data);
        return;
      }
      if (op === "assert_fact") {
        const fact = typeof req.body?.fact === "string" ? req.body.fact.trim().slice(0, 80) : "";
        if (!fact) {
          res.status(400).json({ ok: false, error: "Isi nama fakta." });
          return;
        }
        const data = await bridge.send({
          cmd: "reason_op",
          op,
          fact,
          truth: req.body?.truth !== false,
        });
        res.json(data);
        return;
      }
      if (op === "query") {
        const start = typeof req.body?.start === "string" ? req.body.start.trim().slice(0, 80) : "";
        const goal = typeof req.body?.goal === "string" ? req.body.goal.trim().slice(0, 80) : "";
        if (!start || !goal) {
          res.status(400).json({ ok: false, error: "Isi start dan goal untuk kueri." });
          return;
        }
        const rawDepth = Math.round(Number(req.body?.maxDepth ?? 8));
        const maxDepth = Number.isFinite(rawDepth) ? Math.max(1, Math.min(16, rawDepth)) : 8;
        const data = await bridge.send({
          cmd: "reason_op",
          op,
          start,
          goal,
          goalNeg: req.body?.goalNeg === true,
          maxDepth,
        });
        res.json(data);
        return;
      }
      if (op === "sdm_test") {
        const rawItems = Math.round(Number(req.body?.items ?? 512));
        const items = Number.isFinite(rawItems) ? Math.max(16, Math.min(4096, rawItems)) : 512;
        const data = await bridge.send({ cmd: "reason_op", op, items });
        res.json(data);
        return;
      }
      if (op === "microcortex_test") {
        const rawItems = Math.round(Number(req.body?.items ?? 25000));
        const items = Number.isFinite(rawItems) ? Math.max(100, Math.min(60000, rawItems)) : 25000;
        const rawProbes = Math.round(Number(req.body?.probes ?? 24));
        const probes = Number.isFinite(rawProbes) ? Math.max(1, Math.min(32, rawProbes)) : 24;
        const data = await bridge.send({ cmd: "reason_op", op, items, probes });
        res.json(data);
        return;
      }
      if (op === "ternary_test") {
        const rawItems = Math.round(Number(req.body?.items ?? 50000));
        const items = Number.isFinite(rawItems) ? Math.max(100, Math.min(80000, rawItems)) : 50000;
        const rawProbes = Math.round(Number(req.body?.probes ?? 48));
        const probes = Number.isFinite(rawProbes) ? Math.max(1, Math.min(64, rawProbes)) : 48;
        const data = await bridge.send({ cmd: "reason_op", op, items, probes });
        res.json(data);
        return;
      }
      if (op === "ssm_test") {
        const rawDelay = Math.round(Number(req.body?.delay ?? 256));
        const delay = Number.isFinite(rawDelay) ? Math.max(16, Math.min(512, rawDelay)) : 256;
        const data = await bridge.send({ cmd: "reason_op", op, delay });
        res.json(data);
        return;
      }
      if (op === "fhrr_test") {
        const rawDepth = Math.round(Number(req.body?.depth ?? 6));
        const depth = Number.isFinite(rawDepth) ? Math.max(1, Math.min(6, rawDepth)) : 6;
        const data = await bridge.send({ cmd: "reason_op", op, depth });
        res.json(data);
        return;
      }
      if (op === "int4_test" || op === "active_cortex_test") {
        const defaultItems = op === "active_cortex_test" ? 8000 : 25000;
        const maxItems = op === "active_cortex_test" ? 30000 : 60000;
        const rawItems = Math.round(Number(req.body?.items ?? defaultItems));
        const items = Number.isFinite(rawItems) ? Math.max(100, Math.min(maxItems, rawItems)) : defaultItems;
        const data = await bridge.send({ cmd: "reason_op", op, items });
        res.json(data);
        return;
      }
      if (op === "ingest_knowledge") {
        const key = typeof req.body?.key === "string" ? req.body.key.trim().slice(0, 120) : "";
        const value = typeof req.body?.value === "string" ? req.body.value.trim().slice(0, 400) : "";
        if (!key || !value) {
          res.status(400).json({ ok: false, error: "Isi konsep (key) dan penjelasan (value)." });
          return;
        }
        const data = await bridge.send({ cmd: "reason_op", op, key, value });
        res.json(data);
        return;
      }
      if (op === "knowledge_query") {
        const query = typeof req.body?.query === "string" ? req.body.query.trim().slice(0, 200) : "";
        if (!query) {
          res.status(400).json({ ok: false, error: "Isi kueri konsep." });
          return;
        }
        const data = await bridge.send({ cmd: "reason_op", op, query });
        res.json(data);
        return;
      }
      if (op === "think_speak") {
        const text = typeof req.body?.text === "string" ? req.body.text.trim().slice(0, 300) : "";
        const data = await bridge.send({ cmd: "reason_op", op, text });
        res.json(data);
        return;
      }
      if (op === "thought_speak_test") {
        const data = await bridge.send({ cmd: "reason_op", op });
        res.json(data);
        return;
      }
      if (op === "broca_monitor_test") {
        const rawEta = Number(req.body?.eta ?? 1.2);
        const eta = Number.isFinite(rawEta) ? Math.max(0, Math.min(2.0, rawEta)) : 1.2;
        const data = await bridge.send({ cmd: "reason_op", op, eta });
        res.json(data);
        return;
      }
      if (op === "neural_concept_test") {
        const data = await bridge.send({ cmd: "reason_op", op });
        res.json(data);
        return;
      }
      if (op === "lm_coherence_test") {
        const data = await bridge.send({ cmd: "reason_op", op });
        res.json(data);
        return;
      }
      if (op === "ssm_lm_train") {
        const text = typeof req.body?.text === "string" ? req.body.text.trim().slice(0, 400) : "";
        if (!text) {
          res.status(400).json({ ok: false, error: "Isi kalimat bahasa Indonesia untuk melatih LM." });
          return;
        }
        const rawEpochs = Math.round(Number(req.body?.epochs ?? 6));
        const epochs = Number.isFinite(rawEpochs) ? Math.max(1, Math.min(12, rawEpochs)) : 6;
        const data = await bridge.send({ cmd: "reason_op", op, text, epochs });
        res.json(data);
        return;
      }
      if (op === "ssm_lm_complete") {
        const text = typeof req.body?.text === "string" ? req.body.text.trim().slice(0, 200) : "";
        const rawMax = Math.round(Number(req.body?.maxNew ?? 8));
        const maxNew = Number.isFinite(rawMax) ? Math.max(1, Math.min(16, rawMax)) : 8;
        const data = await bridge.send({ cmd: "reason_op", op, text, maxNew });
        res.json(data);
        return;
      }
      if (
        op === "titans_test" ||
        op === "analogy_test" ||
        op === "theory_test" ||
        op === "morpheme_test" ||
        op === "hierpc_kuramoto_test" ||
        op === "bg_can_test" ||
        op === "do_calculus_test" ||
        op === "titans128_test" ||
        op === "selssm3_test" ||
        op === "ctgw_unified_test"
      ) {
        const data = await bridge.send({ cmd: "reason_op", op });
        res.json(data);
        return;
      }
      if (op === "do_query") {
        const x = typeof req.body?.x === "string" ? req.body.x.trim().slice(0, 64) : "";
        const y = typeof req.body?.y === "string" ? req.body.y.trim().slice(0, 64) : "";
        if (!x || !y) {
          res.status(400).json({ ok: false, error: "Isi variabel intervensi (x) dan target (y)." });
          return;
        }
        const confounders = Array.isArray(req.body?.confounders)
          ? req.body.confounders
              .filter((c: unknown): c is string => typeof c === "string")
              .map((s: string) => s.trim().slice(0, 64))
              .filter(Boolean)
              .slice(0, 8)
          : [];
        const data = await bridge.send({
          cmd: "reason_op",
          op,
          x,
          y,
          xVal: req.body?.xVal !== false,
          confounders,
        });
        res.json(data);
        return;
      }
      if (op === "counterfactual_query") {
        const parseArr = (v: unknown) =>
          Array.isArray(v)
            ? v
                .filter((c: unknown): c is string => typeof c === "string")
                .map((s: string) => s.trim().slice(0, 64))
                .filter(Boolean)
                .slice(0, 8)
            : [];
        const factualOn = parseArr(req.body?.factualOn);
        const factualOff = parseArr(req.body?.factualOff);
        const confounders = parseArr(req.body?.confounders);
        const doPred = typeof req.body?.doPred === "string" ? req.body.doPred.trim().slice(0, 64) : "";
        const target = typeof req.body?.target === "string" ? req.body.target.trim().slice(0, 64) : "";
        if (!doPred || !target) {
          res.status(400).json({ ok: false, error: "Isi variabel intervensi (doPred) dan target kontrafaktual." });
          return;
        }
        const data = await bridge.send({
          cmd: "reason_op",
          op,
          factualOn,
          factualOff,
          doPred,
          doVal: req.body?.doVal !== false,
          target,
          confounders,
        });
        res.json(data);
        return;
      }
      if (op === "analogy_solve") {
        const a = typeof req.body?.a === "string" ? req.body.a.trim().slice(0, 80) : "";
        const b = typeof req.body?.b === "string" ? req.body.b.trim().slice(0, 80) : "";
        const c = typeof req.body?.c === "string" ? req.body.c.trim().slice(0, 80) : "";
        if (!a || !b || !c) {
          res.status(400).json({ ok: false, error: "Isi A, B, dan C untuk analogi (A : B :: C : ?)." });
          return;
        }
        const data = await bridge.send({ cmd: "reason_op", op, a, b, c });
        res.json(data);
        return;
      }
      if (op === "creative_blend") {
        const seedA = typeof req.body?.seedA === "string" ? req.body.seedA.trim().slice(0, 80) : "";
        const seedB = typeof req.body?.seedB === "string" ? req.body.seedB.trim().slice(0, 80) : "";
        if (!seedA || !seedB) {
          res.status(400).json({ ok: false, error: "Isi dua konsep pemicu (seedA & seedB) untuk sintesis kreatif." });
          return;
        }
        const data = await bridge.send({ cmd: "reason_op", op, seedA, seedB });
        res.json(data);
        return;
      }
      if (op === "abduce_observe") {
        const present = Array.isArray(req.body?.present)
          ? req.body.present
              .filter((x: unknown): x is string => typeof x === "string")
              .map((s: string) => s.trim().slice(0, 64))
              .filter(Boolean)
              .slice(0, 16)
          : [];
        const absent = Array.isArray(req.body?.absent)
          ? req.body.absent
              .filter((x: unknown): x is string => typeof x === "string")
              .map((s: string) => s.trim().slice(0, 64))
              .filter(Boolean)
              .slice(0, 16)
          : [];
        const queryTarget =
          typeof req.body?.queryTarget === "string" ? req.body.queryTarget.trim().slice(0, 64) : "";
        if (present.length === 0 && absent.length === 0) {
          res.status(400).json({ ok: false, error: "Isi minimal satu observasi hadir (present) atau absen (absent)." });
          return;
        }
        const data = await bridge.send({ cmd: "reason_op", op, present, absent, queryTarget });
        res.json(data);
        return;
      }
      if (op === "clear_knowledge") {
        const data = await bridge.send({ cmd: "reason_op", op });
        res.json(data);
        return;
      }
      res.status(400).json({ ok: false, error: "Invalid reason op" });
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  if (process.env.NODE_ENV !== "production") {
    const { createServer: createViteServer } = await import("vite");
    const vite = await createViteServer({
      server: { middlewareMode: true, hmr: false },
      appType: "spa",
    });
    app.use(vite.middlewares);
  } else {
    const distDir = path.join(ROOT_DIR, "dist");
    app.use(express.static(distDir));
    app.get("*", (_req, res) => {
      res.sendFile(path.join(distDir, "index.html"));
    });
  }

  app.listen(PORT, "0.0.0.0", () => {
    console.log(`SplitBrain living cortical server listening on http://0.0.0.0:${PORT}`);
    bridge.send({ cmd: "state" }).catch((err) => {
      console.error("Warmup error:", err);
    });
  });
}

bootstrap();
