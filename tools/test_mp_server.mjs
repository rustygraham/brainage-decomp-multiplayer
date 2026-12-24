#!/usr/bin/env node
/**
 * Brain Age Multiplayer — Cloudflare Workers + Durable Objects Server Protocol Test.
 *
 * Spawns `wrangler dev --port <port> --var FAST_TIMERS:1` (or connects to --url)
 * and exercises every HTTP & WebSocket protocol path end-to-end:
 *   1. GET /health + CORS + edge validation (invalid code / non-WS / bad mode)
 *   2. Public matchmaking (2 players join -> ready accel -> identical matchSeed;
 *      3rd player during active race routed to a fresh public room)
 *   3. Private rooms (unambiguous 4-char code, non-host start rejected, host start)
 *   4. Live progress snapshot + mid-race disconnect (0xffff LEFT) + resolution
 *   5. DNF grace timer alarm (0xfffe DNF)
 *   6. Anti-cheat sanity check (impossible finish -> finish_rejected + DNF)
 *   7. Play Again loop (resets lobby -> Round 2 with new matchSeed)
 *   8. Ping / pong latency echo
 *   9. FeedbackDO + POST/GET /api/feedback (validation, honeypot, admin auth, HTML viewer, 429 rate limit, originHost/clientTag)
 *  10. Cross-fork matchmaking & completion (distinct Origin + X-Client-Id tags)
 *  11. Protocol version gate (426 on HTTP/WS query + 4003 on WS join)
 *  12. Zero-redeploy edge blocklist (BLOCKED_ORIGINS exact/wildcard + BLOCKED_CLIENT_IDS)
 */

import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import fs from "node:fs";
import http from "node:http";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  PROTOCOL_VERSION,
  extractOriginHost,
  matchesBlockedClientId,
  matchesBlockedOrigin,
  parseBlocklist,
  sanitizeClientTag,
} from "../server/src/protocol.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_DIR = path.resolve(__dirname, "..");
const SERVER_DIR = path.join(REPO_DIR, "server");
const WRANGLER_BIN = path.join(SERVER_DIR, "node_modules", "wrangler", "bin", "wrangler.js");

const CODE_ALPHABET_STR = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";
const CODE_ALPHABET = /^[23456789ABCDEFGHJKMNPQRSTUVWXYZ]{4}$/;
const SCORE_DNF = 0xfffe;
const SCORE_LEFT = 0xffff;

function parseArgs(argv) {
  const opts = { port: 8787, url: null };
  for (let i = 2; i < argv.length; i++) {
    if (argv[i] === "--port" && argv[i + 1]) {
      opts.port = Number(argv[++i]);
    } else if (argv[i] === "--url" && argv[i + 1]) {
      opts.url = argv[++i].replace(/\/+$/, "");
    }
  }
  return opts;
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

async function waitForHealth(baseUrl, timeoutMs = 30000) {
  const deadline = Date.now() + timeoutMs;
  while (Date.now() < deadline) {
    try {
      const res = await fetch(`${baseUrl}/health`);
      if (res.ok) {
        const data = await res.json();
        if (data?.ok) return data;
      }
    } catch {
      /* server starting */
    }
    await sleep(250);
  }
  throw new Error(`Timed out waiting for ${baseUrl}/health`);
}

class TestClient {
  constructor(wsUrl, label = "client", wsHeaders = null) {
    this.label = label;
    this.queue = [];
    this.waiters = [];
    this.closed = false;
    this.closeInfo = null;
    this.closeWaiters = [];
    this.ws = wsHeaders ? new WebSocket(wsUrl, { headers: wsHeaders }) : new WebSocket(wsUrl);
    this.openPromise = new Promise((resolve, reject) => {
      const timer = setTimeout(() => reject(new Error(`${label}: WS open timeout`)), 10000);
      this.ws.addEventListener("open", () => {
        clearTimeout(timer);
        resolve();
      });
      this.ws.addEventListener("error", (ev) => {
        clearTimeout(timer);
        reject(new Error(`${label}: WS error ${ev?.message || ""}`));
      });
    });
    this.ws.addEventListener("message", (ev) => {
      let msg;
      try {
        msg = JSON.parse(String(ev.data));
      } catch {
        return;
      }
      for (let i = 0; i < this.waiters.length; i++) {
        const w = this.waiters[i];
        if (w.predicate(msg)) {
          this.waiters.splice(i, 1);
          clearTimeout(w.timer);
          w.resolve(msg);
          return;
        }
      }
      this.queue.push(msg);
    });
    this.ws.addEventListener("close", (ev) => {
      this.closed = true;
      this.closeInfo = { code: ev.code, reason: ev.reason };
      const pending = this.closeWaiters.splice(0, this.closeWaiters.length);
      for (const w of pending) {
        clearTimeout(w.timer);
        w.resolve(this.closeInfo);
      }
    });
  }

  async ready() {
    await this.openPromise;
  }

  waitForClose(timeoutMs = 5000) {
    if (this.closed) return Promise.resolve(this.closeInfo);
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        const idx = this.closeWaiters.indexOf(entry);
        if (idx >= 0) this.closeWaiters.splice(idx, 1);
        reject(new Error(`${this.label}: timed out waiting for WS close`));
      }, timeoutMs);
      const entry = { resolve, reject, timer };
      this.closeWaiters.push(entry);
    });
  }

  send(obj) {
    this.ws.send(JSON.stringify(obj));
  }

  waitFor(predicate, timeoutMs = 8000, desc = "message") {
    for (let i = 0; i < this.queue.length; i++) {
      if (predicate(this.queue[i])) {
        return Promise.resolve(this.queue.splice(i, 1)[0]);
      }
    }
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        const idx = this.waiters.indexOf(entry);
        if (idx >= 0) this.waiters.splice(idx, 1);
        reject(new Error(`${this.label}: timed out waiting for ${desc} (queued=${this.queue.map((m) => m.type).join(",")})`));
      }, timeoutMs);
      const entry = { predicate, resolve, reject, timer };
      this.waiters.push(entry);
    });
  }

  close() {
    try {
      this.ws.close(1000, "test done");
    } catch {
      /* ignore */
    }
  }
}

async function postJson(baseUrl, route, body, extraHeaders = {}) {
  const res = await fetch(`${baseUrl}${route}`, {
    method: "POST",
    headers: { "Content-Type": "application/json", ...extraHeaders },
    body: JSON.stringify(body),
  });
  const data = await res.json();
  return { status: res.status, headers: res.headers, data };
}

function httpGetRaw(fullUrl, headers = {}) {
  return new Promise((resolve, reject) => {
    const u = new URL(fullUrl);
    const req = http.request(
      {
        hostname: u.hostname,
        port: u.port || 80,
        path: `${u.pathname}${u.search}`,
        method: "GET",
        headers,
      },
      (res) => {
        const chunks = [];
        res.on("data", (d) => chunks.push(d));
        res.on("end", () => {
          const text = Buffer.concat(chunks).toString("utf8");
          let data = null;
          try {
            data = JSON.parse(text);
          } catch {
            /* non-json */
          }
          resolve({ status: res.statusCode, headers: res.headers, text, data });
        });
      }
    );
    req.on("error", reject);
    req.end();
  });
}

function toWsUrl(baseUrl, wsPath, name, color = 1, extraQuery = {}) {
  const u = new URL(baseUrl);
  const proto = u.protocol === "https:" ? "wss:" : "ws:";
  const q = new URLSearchParams({ name, color: String(color), ...extraQuery });
  return `${proto}//${u.host}${wsPath}?${q.toString()}`;
}

async function runTests(baseUrl, serverLogs = null) {
  const openClients = [];
  const connect = async (wsPath, name, color = 1, opts = {}) => {
    const c = new TestClient(
      toWsUrl(baseUrl, wsPath, name, color, opts.query || {}),
      name,
      opts.headers || null
    );
    openClients.push(c);
    await c.ready();
    return c;
  };

  try {
    // 0. Reconcile room-code alphabet 1:1 between server/src/protocol.js and src/platform/web_lobby.c
    {
      const protoSrc = fs.readFileSync(path.join(SERVER_DIR, "src", "protocol.js"), "utf8");
      const lobbySrc = fs.readFileSync(path.join(REPO_DIR, "src", "platform", "web_lobby.c"), "utf8");
      const mProto = protoSrc.match(/export const CODE_ALPHABET = "([^"]+)"/);
      const mLobby = lobbySrc.match(/static const char CODE_KEYS\[\d+\] = "([^"]+)"/);
      assert.ok(mProto && mLobby, "Failed to extract CODE_ALPHABET / CODE_KEYS");
      assert.equal(mProto[1], CODE_ALPHABET_STR, "protocol.js CODE_ALPHABET mismatch");
      assert.equal(mLobby[1], mProto[1], "web_lobby.c CODE_KEYS must match protocol.js CODE_ALPHABET 1:1");
      assert.ok(!/[0O1IL]/.test(mProto[1]), "Ambiguous characters 0/O/1/I/L must be excluded");
      console.log(`[PASS] 0. Room-code alphabet reconciled 1:1 (${mProto[1].length} chars, no 0/O/1/I/L)`);
    }

    // 0b. Unit-check protocol.js multi-fork & blocklist helpers
    {
      assert.equal(PROTOCOL_VERSION, 1);
      assert.equal(sanitizeClientTag("  My-Fork_01!!  "), "my-fork_01");
      assert.equal(sanitizeClientTag(""), "byor");
      assert.equal(sanitizeClientTag("!!!"), "byor");
      assert.equal(sanitizeClientTag("abcdefghijklmnopqrstuvwxyz12345"), "abcdefghijklmnopqrstuvwx");

      assert.equal(
        extractOriginHost({ headers: new Headers({ Origin: "https://Some-Fork.GitHub.io" }) }),
        "some-fork.github.io"
      );
      assert.equal(
        extractOriginHost({ headers: new Headers({ Referer: "https://custom-fork.example/play/?room=ABCD" }) }),
        "custom-fork.example"
      );
      assert.equal(
        extractOriginHost({ headers: new Headers({ Origin: "http://127.0.0.1:8080" }) }),
        "127.0.0.1"
      );
      assert.equal(extractOriginHost({ headers: new Headers() }), "");

      const list = parseBlocklist("evil-fork.github.io, *.bad.example\n  OTHER.TEST ");
      assert.deepEqual(list, ["evil-fork.github.io", "*.bad.example", "other.test"]);
      assert.equal(matchesBlockedOrigin("evil-fork.github.io", list), true);
      assert.equal(matchesBlockedOrigin("sub.bad.example", list), true);
      assert.equal(matchesBlockedOrigin("deep.sub.bad.example", list), true);
      assert.equal(matchesBlockedOrigin("bad.example", list), false);
      assert.equal(matchesBlockedOrigin("good-fork.github.io", list), false);
      assert.equal(matchesBlockedClientId("CHEATER-MOD", "cheater-mod, spam_bot"), true);
      assert.equal(matchesBlockedClientId("byor", "cheater-mod, spam_bot"), false);
      console.log("[PASS] 0b. protocol.js clientTag, originHost, and blocklist helpers verified");
    }

    // 1. Health + CORS + Edge validation
    {
      const res = await fetch(`${baseUrl}/health`);
      assert.equal(res.status, 200);
      assert.equal(res.headers.get("access-control-allow-origin"), "*");
      const body = await res.json();
      assert.deepEqual(body, {
        ok: true,
        service: "brainage-multiplayer",
        version: 1,
        protocolVersion: 1,
      });

      const preflight = await fetch(`${baseUrl}/api/status`, { method: "OPTIONS" });
      assert.equal(preflight.status, 204);
      const allowHeaders = (preflight.headers.get("access-control-allow-headers") || "").toLowerCase();
      assert.ok(allowHeaders.includes("x-client-id"), `Expected X-Client-Id in Access-Control-Allow-Headers, got: ${allowHeaders}`);
      assert.ok(allowHeaders.includes("content-type"));
      assert.ok(allowHeaders.includes("authorization"));

      const badMode = await postJson(baseUrl, "/api/rooms", { mode: "calc999" });
      assert.equal(badMode.status, 400);

      const badCode = await fetch(`${baseUrl}/ws/room/BAD!CODE`);
      assert.equal(badCode.status, 400);

      const noUpgrade = await fetch(`${baseUrl}/ws/room/ABCD`);
      assert.equal(noUpgrade.status, 426);
      console.log("[PASS] 1. Health (protocolVersion=1), CORS (X-Client-Id), and edge validation");
    }

    // 2. Public Matchmaking + Ready Acceleration + Active Room Retirement
    {
      const m1 = await postJson(baseUrl, "/api/matchmake", { mode: "calc30" });
      assert.equal(m1.status, 200);
      assert.match(m1.data.roomCode, /^PUB-[23456789ABCDEFGHJKMNPQRSTUVWXYZ]{4,8}$/);
      assert.equal(m1.data.questionCount, 30);

      const c1 = await connect(m1.data.wsPath, "Alice", 2);
      const s1a = await c1.waitFor((m) => m.type === "room_state" && m.roster.length === 1, 5000, "p1 room_state");
      assert.equal(s1a.phase, "waiting");

      // Verify GET /api/status reports 1 waiting in calc30, 0 in calc50 & calc100
      {
        const st1 = await fetch(`${baseUrl}/api/status`).then((r) => r.json());
        assert.equal(st1.ok, true);
        assert.equal(st1.queues.calc30.waiting, 1);
        assert.equal(st1.queues.calc50.waiting, 0);
        assert.equal(st1.queues.calc100.waiting, 0);
      }

      const m2 = await postJson(baseUrl, "/api/matchmake", { mode: "calc30" });
      assert.equal(m2.status, 200);
      assert.equal(m2.data.roomCode, m1.data.roomCode, "2nd public player must join same open room");

      const c2 = await connect(m2.data.wsPath, "Bob", 5);
      const [s1b, s2b] = await Promise.all([
        c1.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000, "p1 2-player state"),
        c2.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000, "p2 2-player state"),
      ]);
      assert.equal(s1b.phase, "countdown");
      assert.equal(s2b.phase, "countdown");
      assert.notEqual(s1b.myAid, s2b.myAid);

      // Verify GET /api/status increments to 2 waiting
      {
        const st2 = await fetch(`${baseUrl}/api/status`).then((r) => r.json());
        assert.equal(st2.queues.calc30.waiting, 2);
      }

      // Ping/pong check
      c1.send({ type: "ping", t: 424242 });
      const pong = await c1.waitFor((m) => m.type === "pong", 3000, "pong");
      assert.equal(pong.t, 424242);
      assert.ok(typeof pong.serverNow === "number" && pong.serverNow > 0);

      // Both ready -> accelerated start -> identical matchSeed
      c1.send({ type: "ready", ready: true });
      c2.send({ type: "ready", ready: true });

      const [ms1, ms2] = await Promise.all([
        c1.waitFor((m) => m.type === "match_start", 6000, "p1 match_start"),
        c2.waitFor((m) => m.type === "match_start", 6000, "p2 match_start"),
      ]);
      assert.equal(ms1.matchSeed, ms2.matchSeed);
      assert.ok(ms1.matchSeed > 0);
      assert.equal(ms1.activeMask, 3);
      assert.equal(ms1.questionCount, 30);
      assert.notEqual(ms1.myAid, ms2.myAid);

      // Once match starts, GET /api/status must reset calc30 waiting back to 0!
      {
        const st0 = await fetch(`${baseUrl}/api/status`).then((r) => r.json());
        assert.equal(st0.queues.calc30.waiting, 0, "waiting count must reset to 0 once match starts");
      }

      // Verify join -> disconnect decrements waiting count cleanly back to 0
      const mDec = await postJson(baseUrl, "/api/matchmake", { mode: "calc50" });
      const cDec1 = await connect(mDec.data.wsPath, "Dec1", 1);
      await cDec1.waitFor((m) => m.type === "room_state" && m.roster.length === 1, 5000);
      const cDec2 = await connect(mDec.data.wsPath, "Dec2", 2);
      await cDec2.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000);
      assert.equal((await fetch(`${baseUrl}/api/status`).then((r) => r.json())).queues.calc50.waiting, 2);
      cDec2.close();
      await cDec1.waitFor((m) => m.type === "room_state" && m.roster.length === 1, 5000);
      assert.equal((await fetch(`${baseUrl}/api/status`).then((r) => r.json())).queues.calc50.waiting, 1);
      cDec1.close();
      await sleep(250);
      assert.equal((await fetch(`${baseUrl}/api/status`).then((r) => r.json())).queues.calc50.waiting, 0);

      // 3rd player calling matchmake while room is racing gets a fresh room code
      const m3 = await postJson(baseUrl, "/api/matchmake", { mode: "calc30" });
      assert.equal(m3.status, 200);
      assert.notEqual(m3.data.roomCode, m1.data.roomCode, "matchmaker must assign a fresh room once previous room started");

      c1.close();
      c2.close();
      console.log(`[PASS] 2. Public matchmaking, GET /api/status live counts (0->1->2->0), ping/pong, ready accel (seed=${ms1.matchSeed})`);
    }

    // 3. Private Room + Host Authority + calc50 mode
    {
      const r = await postJson(baseUrl, "/api/rooms", { mode: "calc50" });
      assert.equal(r.status, 200);
      assert.match(r.data.roomCode, CODE_ALPHABET);
      assert.equal(r.data.questionCount, 50);

      const host = await connect(r.data.wsPath, "Host", 1);
      await host.waitFor((m) => m.type === "room_state" && m.roster.length === 1);

      const guest = await connect(r.data.wsPath, "Guest", 4);
      await Promise.all([
        host.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
        guest.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
      ]);

      // Non-host start must be rejected
      guest.send({ type: "host_start" });
      const err = await guest.waitFor((m) => m.type === "error", 4000, "NOT_HOST error");
      assert.equal(err.code, "NOT_HOST");

      // Host start launches match
      host.send({ type: "host_start" });
      const [msH, msG] = await Promise.all([
        host.waitFor((m) => m.type === "match_start", 6000, "host match_start"),
        guest.waitFor((m) => m.type === "match_start", 6000, "guest match_start"),
      ]);
      assert.equal(msH.matchSeed, msG.matchSeed);
      assert.equal(msH.questionCount, 50);

      host.close();
      guest.close();

      // Also verify calc100 public matchmaking & private room creation
      const pub100 = await postJson(baseUrl, "/api/matchmake", { mode: "calc100" });
      assert.equal(pub100.status, 200);
      assert.equal(pub100.data.mode, "calc100");
      assert.equal(pub100.data.questionCount, 100);

      const priv100 = await postJson(baseUrl, "/api/rooms", { mode: "calc100" });
      assert.equal(priv100.status, 200);
      assert.equal(priv100.data.mode, "calc100");
      assert.equal(priv100.data.questionCount, 100);
      assert.match(priv100.data.roomCode, CODE_ALPHABET);
      console.log(`[PASS] 3. Private room (${r.data.roomCode}, calc50), calc100 (${priv100.data.roomCode}), & host authority`);
    }

    // 4. Progress Sync + Mid-Race Disconnect (0xffff LEFT) + Clean Resolution
    {
      const r = await postJson(baseUrl, "/api/rooms", { mode: "calc30" });
      const p1 = await connect(r.data.wsPath, "Racer1", 0);
      await p1.waitFor((m) => m.type === "room_state" && m.roster.length === 1);
      const p2 = await connect(r.data.wsPath, "Racer2", 3);
      await Promise.all([
        p1.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
        p2.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
      ]);
      p1.send({ type: "host_start" });
      const [ms1] = await Promise.all([
        p1.waitFor((m) => m.type === "match_start", 6000),
        p2.waitFor((m) => m.type === "match_start", 6000),
      ]);

      p1.send({ type: "progress", q: 14 });
      const snap1 = await p2.waitFor(
        (m) => m.type === "race_snapshot" && m.roster.some((x) => x.aid === 0 && x.solved === 14),
        4000,
        "progress snapshot"
      );
      assert.ok(snap1);

      // Player 2 disconnects mid-race
      p2.close();
      const leftSnap = await p1.waitFor(
        (m) => m.type === "race_snapshot" && m.roster.some((x) => x.aid === 1 && x.status === 3 && x.finishFrames === SCORE_LEFT),
        5000,
        "disconnect LEFT snapshot"
      );
      assert.ok(leftSnap);

      // Wait past fast anti-cheat minimum wall time, then Player 1 finishes
      const waitMs = Math.max(0, ms1.serverStartMs + 350 - Date.now());
      if (waitMs > 0) await sleep(waitMs);
      p1.send({ type: "finish", frames: 900 });

      const over = await p1.waitFor((m) => m.type === "match_over", 5000, "match_over after disconnect");
      assert.equal(over.standings.length, 2);
      assert.equal(over.standings[0].aid, 0);
      assert.equal(over.standings[0].rank, 1);
      assert.equal(over.standings[0].finishFrames, 900);
      assert.equal(over.standings[1].aid, 1);
      assert.equal(over.standings[1].status, 3);
      assert.equal(over.standings[1].finishFrames, SCORE_LEFT);

      p1.close();
      console.log("[PASS] 4. Live progress sync & mid-race disconnect (0xffff LEFT) resolution");
    }

    // 5. DNF Grace Timer Alarm (0xfffe DNF)
    {
      const r = await postJson(baseUrl, "/api/rooms", { mode: "calc30" });
      const p1 = await connect(r.data.wsPath, "Fast", 2);
      await p1.waitFor((m) => m.type === "room_state" && m.roster.length === 1);
      const p2 = await connect(r.data.wsPath, "Staller", 6);
      await Promise.all([
        p1.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
        p2.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
      ]);
      p1.send({ type: "host_start" });
      const [ms1] = await Promise.all([
        p1.waitFor((m) => m.type === "match_start", 6000),
        p2.waitFor((m) => m.type === "match_start", 6000),
      ]);

      const waitMs = Math.max(0, ms1.serverStartMs + 350 - Date.now());
      if (waitMs > 0) await sleep(waitMs);
      p1.send({ type: "finish", frames: 850 });

      const graceSnap = await p2.waitFor(
        (m) => m.type === "race_snapshot" && m.dnfEndsAt !== null,
        4000,
        "dnfEndsAt snapshot"
      );
      assert.ok(graceSnap.dnfEndsAt > Date.now() - 2000);

      // Player 2 never finishes -> DNF alarm fires (~1.5s in FAST_TIMERS=1)
      const [over1, over2] = await Promise.all([
        p1.waitFor((m) => m.type === "match_over", 8000, "p1 match_over on DNF alarm"),
        p2.waitFor((m) => m.type === "match_over", 8000, "p2 match_over on DNF alarm"),
      ]);
      assert.equal(over1.standings[0].aid, 0);
      assert.equal(over1.standings[0].finishFrames, 850);
      assert.equal(over1.standings[1].aid, 1);
      assert.equal(over1.standings[1].status, 2);
      assert.equal(over1.standings[1].finishFrames, SCORE_DNF);
      assert.deepEqual(over1.standings, over2.standings);

      p1.close();
      p2.close();
      console.log("[PASS] 5. DNF grace alarm (0xfffe DNF) & authoritative standings");
    }

    // 6 & 7. Anti-Cheat Sanity Check + Play Again Cycle
    {
      const r = await postJson(baseUrl, "/api/rooms", { mode: "calc30" });
      const p1 = await connect(r.data.wsPath, "Fair", 1);
      await p1.waitFor((m) => m.type === "room_state" && m.roster.length === 1);
      const p2 = await connect(r.data.wsPath, "Cheater", 7, {
        query: { client: "suspicious-fork", v: "1" },
        headers: { Origin: "https://suspicious-fork.example", "X-Client-Id": "suspicious-fork" },
      });
      await Promise.all([
        p1.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
        p2.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
      ]);
      p2.send({ type: "join", name: "Cheater", clientTag: "suspicious-fork", protocolVersion: 1 });
      await Promise.all([
        p1.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
        p2.waitFor((m) => m.type === "room_state" && m.roster.length === 2),
      ]);
      p1.send({ type: "host_start" });
      const [ms1] = await Promise.all([
        p1.waitFor((m) => m.type === "match_start", 6000),
        p2.waitFor((m) => m.type === "match_start", 6000),
      ]);

      // Impossible finish claim (< 240 frames)
      p2.send({ type: "finish", frames: 15 });
      const rej = await p2.waitFor((m) => m.type === "finish_rejected", 4000, "finish_rejected");
      assert.equal(rej.reason, "IMPOSSIBLE_TIME");

      if (Array.isArray(serverLogs)) {
        await sleep(150);
        const joinedLogs = serverLogs.join("");
        assert.ok(
          joinedLogs.includes('"event":"finish_rejected"') &&
            joinedLogs.includes('"originHost":"suspicious-fork.example"') &&
            joinedLogs.includes('"clientTag":"suspicious-fork"') &&
            joinedLogs.includes('"claimedFrames":15') &&
            joinedLogs.includes('"serverElapsedMs":'),
          `Expected structured origin-tagged finish_rejected warning in server logs, got tail:\n${joinedLogs.slice(-800)}`
        );
      }

      const waitMs = Math.max(0, ms1.serverStartMs + 350 - Date.now());
      if (waitMs > 0) await sleep(waitMs);
      p1.send({ type: "finish", frames: 920 });

      const [over1, over2] = await Promise.all([
        p1.waitFor((m) => m.type === "match_over", 5000),
        p2.waitFor((m) => m.type === "match_over", 5000),
      ]);
      assert.equal(over1.standings[0].aid, 0);
      assert.equal(over1.standings[1].aid, 1);
      assert.equal(over1.standings[1].finishFrames, SCORE_DNF);
      assert.ok(over2);

      // Play Again cycle -> lobby reset -> Round 2 with new matchSeed
      p1.send({ type: "play_again" });
      const [lob1, lob2] = await Promise.all([
        p1.waitFor((m) => m.type === "room_state" && m.phase === "waiting" && m.roster.some((x) => x.ready), 5000, "p1 lobby reset"),
        p2.waitFor((m) => m.type === "room_state" && m.phase === "waiting" && m.roster.some((x) => x.ready), 5000, "p2 lobby reset"),
      ]);
      assert.equal(lob1.activeMask, 0);
      assert.equal(lob2.roster.length, 2);

      // p1 is already ready from play_again; p2 readies -> auto-launch Round 2
      p2.send({ type: "ready", ready: true });
      const [r2a, r2b] = await Promise.all([
        p1.waitFor((m) => m.type === "match_start", 6000, "p1 round 2 match_start"),
        p2.waitFor((m) => m.type === "match_start", 6000, "p2 round 2 match_start"),
      ]);
      assert.equal(r2a.matchSeed, r2b.matchSeed);
      assert.notEqual(r2a.matchSeed, ms1.matchSeed, "Round 2 must use a fresh matchSeed");

      p1.close();
      p2.close();
      console.log(`[PASS] 6 & 7. Anti-cheat finish_rejected & Play Again cycle (seed1=${ms1.matchSeed} -> seed2=${r2a.matchSeed})`);
    }

    // 8. FeedbackDO + POST /api/feedback + GET /api/feedback (validation, honeypot, admin auth, HTML, 429)
    {
      const adminKey = process.env.FEEDBACK_ADMIN_KEY || "test-admin-secret-48";
      const testIp = `203.0.113.${10 + Math.floor(Math.random() * 200)}`;
      const postFb = async (body, ip = testIp, extraHeaders = {}) => {
        const res = await fetch(`${baseUrl}/api/feedback`, {
          method: "POST",
          headers: {
            "Content-Type": "application/json",
            "CF-Connecting-IP": ip,
            ...extraHeaders,
          },
          body: JSON.stringify(body),
        });
        const data = await res.json();
        return { status: res.status, headers: res.headers, data };
      };

      // Validation: missing / too-short message -> 400
      const shortRes = await postFb({ category: "bug", message: "hi" });
      assert.equal(shortRes.status, 400, "Short feedback message must return 400");

      // Honeypot: non-empty website field -> 200 ok without storing
      const hpRes = await postFb({
        category: "other",
        message: "Honeypot spam message should never be stored",
        website: "https://spam.example",
      });
      assert.equal(hpRes.status, 200);
      assert.equal(hpRes.data.ok, true);
      assert.equal(hpRes.data.id, undefined, "Honeypot submission must not create a stored row ID");

      // Valid submission -> 200 { ok: true, id } (with originHost + clientTag recorded in appInfo)
      const uniqueMsg = `Feedback test report ${Date.now()}`;
      const okRes = await postFb(
        {
          category: "bug",
          message: uniqueMsg,
          contact: "@qa-tester",
          appInfo: {
            scene: 3,
            sceneName: "SCENE_TITLE",
            handedness: "left",
            viewport: "1280x820",
          },
        },
        testIp,
        {
          Origin: "https://community-fork.github.io",
          "X-Client-Id": "fork-qa",
        }
      );
      assert.equal(okRes.status, 200, `Expected 200 for valid feedback, got ${okRes.status}: ${JSON.stringify(okRes.data)}`);
      assert.equal(okRes.data.ok, true);
      assert.ok(typeof okRes.data.id === "string" && okRes.data.id.startsWith("fb_"));
      assert.equal(okRes.headers.get("access-control-allow-origin"), "*");

      // GET /api/feedback unauthorized -> 401
      const unauth1 = await fetch(`${baseUrl}/api/feedback`);
      assert.equal(unauth1.status, 401, "Missing admin key must return 401");
      const unauth2 = await fetch(`${baseUrl}/api/feedback`, {
        headers: { Authorization: "Bearer wrong-key" },
      });
      assert.equal(unauth2.status, 401, "Wrong admin key must return 401");

      // GET /api/feedback authorized JSON -> 200 with stored entry and zero honeypot entries
      const listRes = await fetch(`${baseUrl}/api/feedback?format=json&limit=20`, {
        headers: { Authorization: `Bearer ${adminKey}` },
      });
      assert.equal(listRes.status, 200);
      const listData = await listRes.json();
      assert.equal(listData.ok, true);
      assert.ok(Array.isArray(listData.items));
      const found = listData.items.find((it) => it.id === okRes.data.id);
      assert.ok(found, "Stored feedback entry must be returned by GET /api/feedback");
      assert.equal(found.category, "bug");
      assert.equal(found.message, uniqueMsg);
      assert.equal(found.contact, "@qa-tester");
      assert.equal(found.appInfo.handedness, "left");
      assert.equal(found.appInfo.originHost, "community-fork.github.io");
      assert.equal(found.appInfo.clientTag, "fork-qa");
      assert.ok(
        !listData.items.some((it) => it.message.includes("Honeypot spam message")),
        "Honeypot entry must never be persisted"
      );

      // GET /api/feedback HTML table via ?key= and Accept: text/html
      const htmlRes = await fetch(`${baseUrl}/api/feedback?key=${encodeURIComponent(adminKey)}`, {
        headers: { Accept: "text/html,application/xhtml+xml" },
      });
      assert.equal(htmlRes.status, 200);
      assert.match(htmlRes.headers.get("content-type") || "", /text\/html/i);
      const htmlText = await htmlRes.text();
      assert.ok(htmlText.includes(uniqueMsg), "HTML admin viewer must include stored report");

      // Per-IP hourly rate limit: 4 more allowed (total 5), 6th must return 429
      for (let i = 2; i <= 5; i++) {
        const r = await postFb({ category: "suggestion", message: `Rate limit check message #${i}` });
        assert.equal(r.status, 200, `Submission #${i} should succeed`);
      }
      const rateLimited = await postFb({ category: "suggestion", message: "Rate limit check message #6" });
      assert.equal(rateLimited.status, 429, "6th submission within 1 hour from same IP must return 429");

      console.log(`[PASS] 8. FeedbackDO POST/GET /api/feedback (validation 400, honeypot, admin auth 401/200, originHost/clientTag, HTML, rate limit 429)`);
    }

    // 9. Cross-Fork Matchmaking & Complete Race (distinct Origin + X-Client-Id tags)
    {
      const forkAHeaders = {
        Origin: "https://community-fork.github.io",
        "X-Client-Id": "fork-a",
      };
      const familyHeaders = {
        Origin: "https://custom-fork.example",
        "X-Client-Id": "family",
      };

      const mA = await postJson(
        baseUrl,
        "/api/matchmake",
        { mode: "calc50", protocolVersion: 1, clientTag: "fork-a" },
        forkAHeaders
      );
      assert.equal(mA.status, 200);

      const cA = await connect(mA.data.wsPath, "ForkPlayer", 2, {
        query: { client: "fork-a", v: "1" },
        headers: forkAHeaders,
      });
      await cA.waitFor((m) => m.type === "room_state" && m.roster.length === 1, 5000);
      cA.send({ type: "join", name: "ForkPlayer", favColor: 2, clientTag: "fork-a", protocolVersion: 1 });
      await cA.waitFor((m) => m.type === "room_state" && m.roster.length === 1, 5000);

      const mB = await postJson(
        baseUrl,
        "/api/matchmake",
        { mode: "calc50", protocolVersion: 1, clientTag: "family" },
        familyHeaders
      );
      assert.equal(mB.status, 200);
      assert.equal(mB.data.roomCode, mA.data.roomCode, "Cross-fork players must match into the same public room");

      const cB = await connect(mB.data.wsPath, "FamPlayer", 4, {
        query: { client: "family", v: "1" },
        headers: familyHeaders,
      });
      await Promise.all([
        cA.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000),
        cB.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000),
      ]);
      cB.send({ type: "join", name: "FamPlayer", favColor: 4, clientTag: "family", protocolVersion: 1 });
      await Promise.all([
        cA.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000),
        cB.waitFor((m) => m.type === "room_state" && m.roster.length === 2, 5000),
      ]);

      cA.send({ type: "ready", ready: true });
      cB.send({ type: "ready", ready: true });
      const [msA, msB] = await Promise.all([
        cA.waitFor((m) => m.type === "match_start", 6000, "fork-a match_start"),
        cB.waitFor((m) => m.type === "match_start", 6000, "family match_start"),
      ]);
      assert.equal(msA.matchSeed, msB.matchSeed);

      const waitMs = Math.max(0, msA.serverStartMs + 500 - Date.now());
      if (waitMs > 0) await sleep(waitMs);
      cA.send({ type: "finish", frames: 1200 });
      cB.send({ type: "finish", frames: 1350 });

      const [overA, overB] = await Promise.all([
        cA.waitFor((m) => m.type === "match_over", 5000, "fork-a match_over"),
        cB.waitFor((m) => m.type === "match_over", 5000, "family match_over"),
      ]);
      assert.equal(overA.standings.length, 2);
      assert.equal(overA.standings[0].name, "ForkPlayer");
      assert.equal(overA.standings[1].name, "FamPlayer");
      assert.deepEqual(overA.standings, overB.standings);

      cA.close();
      cB.close();
      console.log(`[PASS] 9. Cross-fork matchmaking & race completion (fork-a @ community-fork.github.io vs family @ custom-fork.example)`);
    }

    // 10. Protocol Version Gate (426 on HTTP/WS query + 4003 on WS join)
    {
      const badMm = await postJson(baseUrl, "/api/matchmake", {
        mode: "calc30",
        protocolVersion: 999,
      });
      assert.equal(badMm.status, 426);
      assert.equal(badMm.data.ok, false);
      assert.equal(badMm.data.protocolVersion, 1);

      const badRoom = await postJson(baseUrl, "/api/rooms", {
        mode: "calc30",
        protocolVersion: 999,
      });
      assert.equal(badRoom.status, 426);
      assert.equal(badRoom.data.ok, false);
      assert.equal(badRoom.data.protocolVersion, 1);

      const badWsHttp = await httpGetRaw(`${baseUrl}/ws/room/ABCD?v=999`, {
        Upgrade: "websocket",
        Connection: "Upgrade",
      });
      assert.equal(badWsHttp.status, 426);
      assert.equal(badWsHttp.data?.ok, false);
      assert.equal(badWsHttp.data?.protocolVersion, 1);

      // Connect with valid ?v=1, then send incompatible protocolVersion on WS join -> 4003
      const goodRoom = await postJson(baseUrl, "/api/rooms", { mode: "calc30", protocolVersion: 1 });
      assert.equal(goodRoom.status, 200);
      const oldClient = await connect(goodRoom.data.wsPath, "OldVer", 1, {
        query: { client: "old-fork", v: "1" },
      });
      await oldClient.waitFor((m) => m.type === "room_state", 5000);
      oldClient.send({ type: "join", name: "OldVer", protocolVersion: 999 });
      const closeInfo = await oldClient.waitForClose(5000);
      assert.equal(closeInfo.code, 4003, `Expected WS close 4003 for mismatched join version, got ${JSON.stringify(closeInfo)}`);
      console.log("[PASS] 10. Protocol version gate (426 on /api/matchmake, /api/rooms, /ws?v=999 + WS close 4003 on join)");
    }
  } finally {
    for (const c of openClients) c.close();
  }
}

async function runBlocklistTests(baseUrl) {
  const blockedChecks = [
    {
      label: "exact blocked origin",
      headers: { Origin: "https://evil-fork.github.io", "X-Client-Id": "byor" },
      query: "",
    },
    {
      label: "wildcard blocked subdomain",
      headers: { Origin: "https://sub.bad.example", "X-Client-Id": "byor" },
      query: "",
    },
    {
      label: "blocked X-Client-Id header",
      headers: { Origin: "https://good-fork.github.io", "X-Client-Id": "cheater-mod" },
      query: "",
    },
    {
      label: "blocked ?client= query param",
      headers: { Origin: "https://good-fork.github.io" },
      query: "?client=Cheater-Mod",
    },
  ];

  for (const c of blockedChecks) {
    const rStatus = await fetch(`${baseUrl}/api/status${c.query}`, { headers: c.headers });
    assert.equal(rStatus.status, 403, `${c.label}: /api/status must return 403`);
    assert.equal(rStatus.headers.get("access-control-allow-origin"), "*");
    const dStatus = await rStatus.json();
    assert.equal(dStatus.ok, false);

    const rMm = await postJson(baseUrl, `/api/matchmake${c.query}`, { mode: "calc30", protocolVersion: 1 }, c.headers);
    assert.equal(rMm.status, 403, `${c.label}: /api/matchmake must return 403`);
    assert.equal(rMm.data.ok, false);

    const rRoom = await postJson(baseUrl, `/api/rooms${c.query}`, { mode: "calc30", protocolVersion: 1 }, c.headers);
    assert.equal(rRoom.status, 403, `${c.label}: /api/rooms must return 403`);
    assert.equal(rRoom.data.ok, false);

    const rFb = await postJson(
      baseUrl,
      `/api/feedback${c.query}`,
      { category: "bug", message: "Blocked client feedback test" },
      c.headers
    );
    assert.equal(rFb.status, 403, `${c.label}: /api/feedback must return 403`);
    assert.equal(rFb.data.ok, false);

    const rWs = await httpGetRaw(`${baseUrl}/ws/room/ABCD${c.query}`, {
      ...c.headers,
      Upgrade: "websocket",
      Connection: "Upgrade",
    });
    assert.equal(rWs.status, 403, `${c.label}: /ws/room/ABCD must return 403`);
    assert.equal(rWs.data?.ok, false);
  }

  // Health and OPTIONS remain open even for blocked headers
  const healthRes = await fetch(`${baseUrl}/health`, {
    headers: { Origin: "https://evil-fork.github.io", "X-Client-Id": "cheater-mod" },
  });
  assert.equal(healthRes.status, 200);
  const healthData = await healthRes.json();
  assert.equal(healthData.protocolVersion, 1);

  const optRes = await fetch(`${baseUrl}/api/matchmake`, {
    method: "OPTIONS",
    headers: { Origin: "https://evil-fork.github.io" },
  });
  assert.equal(optRes.status, 204);

  // Non-blocked fork continues working seamlessly (HTTP 200 + WS 101)
  const goodHeaders = { Origin: "https://good-fork.github.io", "X-Client-Id": "byor" };
  const okStatus = await fetch(`${baseUrl}/api/status`, { headers: goodHeaders });
  assert.equal(okStatus.status, 200);

  const okRoom = await postJson(baseUrl, "/api/rooms", { mode: "calc30", protocolVersion: 1, clientTag: "byor" }, goodHeaders);
  assert.equal(okRoom.status, 200);

  const goodWs = new TestClient(
    toWsUrl(baseUrl, okRoom.data.wsPath, "GoodFork", 2, { client: "byor", v: "1" }),
    "GoodFork",
    goodHeaders
  );
  try {
    await goodWs.ready();
    const state = await goodWs.waitFor((m) => m.type === "room_state" && m.roster.length === 1, 5000);
    assert.equal(state.roomCode, okRoom.data.roomCode);
  } finally {
    goodWs.close();
  }

  console.log("[PASS] 11. Edge blocklist (BLOCKED_ORIGINS exact/wildcard + BLOCKED_CLIENT_IDS 403; good fork 200/101; /health 200)");
}

function spawnWrangler(port, extraVars = []) {
  const xdgDir = path.join(SERVER_DIR, ".wrangler", "xdg");
  fs.mkdirSync(xdgDir, { recursive: true });
  const logs = [];
  const args = [
    WRANGLER_BIN,
    "dev",
    "--port",
    String(port),
    "--ip",
    "127.0.0.1",
    "--var",
    "FAST_TIMERS:1",
    "--var",
    `FEEDBACK_ADMIN_KEY:${process.env.FEEDBACK_ADMIN_KEY || "test-admin-secret-48"}`,
  ];
  for (const v of extraVars) {
    args.push("--var", v);
  }
  const child = spawn(process.execPath, args, {
    cwd: SERVER_DIR,
    env: {
      ...process.env,
      XDG_CONFIG_HOME: xdgDir,
      WRANGLER_SEND_METRICS: "false",
    },
    stdio: ["ignore", "pipe", "pipe"],
  });
  child.stdout.on("data", (d) => logs.push(d.toString()));
  child.stderr.on("data", (d) => logs.push(d.toString()));
  child.on("exit", (code) => {
    if (code !== null && code !== 0) {
      console.error(`[wrangler:${port} exited early]`, code, logs.slice(-20).join(""));
    }
  });
  return { child, logs };
}

async function stopWrangler(child) {
  if (!child || child.killed) return;
  child.kill("SIGTERM");
  await sleep(300);
  if (!child.killed) {
    try {
      child.kill("SIGKILL");
    } catch {
      /* ignore */
    }
  }
}

async function main() {
  const opts = parseArgs(process.argv);
  let child = null;
  let blockChild = null;
  let logs = null;
  const baseUrl = opts.url || `http://127.0.0.1:${opts.port}`;

  try {
    if (!opts.url) {
      assert.ok(fs.existsSync(WRANGLER_BIN), `Missing wrangler at ${WRANGLER_BIN} — run npm install in server/`);
      const started = spawnWrangler(opts.port);
      child = started.child;
      logs = started.logs;
      await waitForHealth(baseUrl, 30000);
    }

    await runTests(baseUrl, logs);

    if (!opts.url) {
      await stopWrangler(child);
      child = null;

      const blockPort = opts.port + 1;
      const blockUrl = `http://127.0.0.1:${blockPort}`;
      const startedBlock = spawnWrangler(blockPort, [
        "BLOCKED_ORIGINS:evil-fork.github.io,*.bad.example",
        "BLOCKED_CLIENT_IDS:cheater-mod",
      ]);
      blockChild = startedBlock.child;
      await waitForHealth(blockUrl, 30000);
      await runBlocklistTests(blockUrl);
    }

    console.log("ALL SERVER PROTOCOL TESTS PASSED.");
  } finally {
    await stopWrangler(child);
    await stopWrangler(blockChild);
  }
}

main().catch((err) => {
  console.error("SERVER PROTOCOL TEST FAILED:", err);
  process.exit(1);
});
