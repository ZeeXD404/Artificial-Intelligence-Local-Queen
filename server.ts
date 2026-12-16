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

class SplitBrainBridge {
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

    const targets = [ENGINE_BIN, tmpBin];
    let lastErr = "";
    for (const target of targets) {
      const res = spawnSync(
        "g++",
        ["-O3", "-mavx2", "-mfma", "-fopenmp", "-std=c++17", ENGINE_CPP, "-o", target],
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
        if (msg) console.error(`[splitbrain-cpp] ${msg}`);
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

const bridge = new SplitBrainBridge();

async function bootstrap() {
  const app = express();
  app.use(express.json({ limit: "1mb" }));

  app.get("/api/stats", async (_req, res) => {
    try {
      const data = await bridge.send({ cmd: "stats" });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/tokenize", async (req, res) => {
    try {
      const text = typeof req.body?.text === "string" ? req.body.text : "";
      const data = await bridge.send({ cmd: "tokenize", text });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/chat", async (req, res) => {
    try {
      const prompt = typeof req.body?.prompt === "string" ? req.body.prompt.trim() : "";
      if (!prompt) {
        res.status(400).json({ ok: false, error: "Prompt is required" });
        return;
      }
      const data = await bridge.send({
        cmd: "chat",
        prompt,
        maxTokens: Number(req.body?.maxTokens ?? 64),
        temperature: Number(req.body?.temperature ?? 0.15),
        topK: Number(req.body?.topK ?? 6),
        maxHops: Number(req.body?.maxHops ?? 3),
      });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/ingest", async (req, res) => {
    try {
      const subject = typeof req.body?.subject === "string" ? req.body.subject.trim() : "";
      const relation = typeof req.body?.relation === "string" ? req.body.relation.trim() : "";
      const object = typeof req.body?.object === "string" ? req.body.object.trim() : "";
      const adapt = req.body?.adapt === false || req.body?.adapt === 0 ? 0 : 1;
      if (!subject || !relation || !object) {
        res.status(400).json({ ok: false, error: "Subject, relation, and object are required" });
        return;
      }
      const data = await bridge.send({
        cmd: "ingest",
        subject,
        relation,
        object,
        adapt,
      });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.delete("/api/facts/:id", async (req, res) => {
    try {
      const id = Number(req.params.id);
      if (!Number.isInteger(id) || id < 0) {
        res.status(400).json({ ok: false, error: "Invalid fact id" });
        return;
      }
      const data = await bridge.send({ cmd: "delete", id });
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/retrain", async (req, res) => {
    try {
      const alpha = Number(req.body?.alpha ?? 0);
      const steps = Math.max(40, Math.min(600, Number(req.body?.steps ?? 300)));
      const data = await bridge.send(
        alpha > 0 ? { cmd: "retrain", alpha } : { cmd: "retrain", steps }
      );
      res.json(data);
    } catch (err) {
      res.status(500).json({ ok: false, error: err instanceof Error ? err.message : "Engine error" });
    }
  });

  app.post("/api/consolidate", async (req, res) => {
    try {
      const text = typeof req.body?.text === "string" ? req.body.text.trim() : "";
      if (text.length < 12) {
        res.status(400).json({ ok: false, error: "Provide at least one informative sentence to consolidate." });
        return;
      }
      const data = await bridge.send({ cmd: "consolidate", text });
      res.json(data);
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
    console.log(`SplitBrain server listening on http://0.0.0.0:${PORT}`);
    // Pre-warm the C++ daemon
    bridge.send({ cmd: "stats" }).catch((err) => {
      console.error("Warmup error:", err);
    });
  });
}

bootstrap();
