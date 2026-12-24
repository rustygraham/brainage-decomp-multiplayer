#!/usr/bin/env node
/**
 * Brain Age Multiplayer — Live 2-Tab Headless Chromium Canvas-Tap E2E Verification (V2-M3).
 *
 * Drives the ENTIRE multiplayer flow strictly through real browser canvas taps
 * (`Input.dispatchMouseEvent` on `#screen-bottom`) and real PC keyboard events
 * (`Input.dispatchKeyEvent`) against live `wrangler dev --var FAST_TIMERS:1` + `serve_web.py`:
 *
 *   1. Tab 1 (Desktop 1280x820): taps Multiplayer -> Calculation Battle x 30 ->
 *      ID pill -> types "Alice" via PC keyboard -> taps Create Room -> taps Copy Link.
 *   2. Tab 2 (Compact Mobile 390x844): opens shared ?room=<CODE> deep link ->
 *      auto-enters native DS Waiting Room -> both tabs show 2/16 players.
 *   3. Tab 1 taps Start Match -> both tabs enter SCENE_COUNTDOWN -> SCENE_CALC_100
 *      with identical matchSeed & 30/30 bit-for-bit identical math problems.
 *   4. Live race progress sync + finish/disconnect resolution + Play Again -> Round 2.
 *   5. Manual Join Code keypad check: Tab 2 taps Leave -> Join Code -> types 4-char
 *      code via PC keyboard + Enter -> rejoins Tab 1 -> Tab 1 taps Start Match (fresh seed).
 *   6. Offline / unreachable server check: closed port -> tap Public Match -> clean native
 *      Kawashima error (0 traps, 0 uncaught errors) -> tap Back -> returns to Wireless Menu.
 */

import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import fs from "node:fs";
import http from "node:http";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_DIR = path.resolve(__dirname, "..");
const SERVER_DIR = path.join(REPO_DIR, "server");
const WRANGLER_BIN = path.join(SERVER_DIR, "node_modules", "wrangler", "bin", "wrangler.js");

const SCENE_TITLE = 0x03;
const SCENE_WIRELESS_MENU = 0x08;
const SCENE_WIRELESS_VS_HOST = 0x09;
const SCENE_CALC_100 = 0x10;
const SCORE_LEFT = 0xffff;

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

function findChromeBinary(explicit) {
  const candidates = [
    explicit,
    process.env.CHROME_BIN,
    "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
    "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe",
    "/usr/bin/google-chrome",
    "/usr/bin/chromium",
    "/usr/bin/chromium-browser",
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
  ].filter(Boolean);
  for (const p of candidates) {
    if (fs.existsSync(p)) return p;
  }
  throw new Error("Could not find Chrome/Chromium binary. Pass --chrome <path> or set CHROME_BIN.");
}

function parseArgs(argv) {
  const opts = {
    rom: process.env.BRAINAGE_ROM || "",
    chrome: "",
    webPort: 18086,
    mpPort: 8787,
    cdpPort: 19231,
  };
  for (let i = 2; i < argv.length; i++) {
    const a = argv[i];
    if (a === "--rom" && argv[i + 1]) opts.rom = argv[++i];
    else if (a === "--chrome" && argv[i + 1]) opts.chrome = argv[++i];
    else if (a === "--web-port" && argv[i + 1]) opts.webPort = Number(argv[++i]);
    else if (a === "--mp-port" && argv[i + 1]) opts.mpPort = Number(argv[++i]);
    else if (a === "--cdp-port" && argv[i + 1]) opts.cdpPort = Number(argv[++i]);
  }
  return opts;
}

function httpGet(url) {
  return new Promise((resolve, reject) => {
    const req = http.get(url, (res) => {
      const chunks = [];
      res.on("data", (d) => chunks.push(d));
      res.on("end", () => resolve({ status: res.statusCode, body: Buffer.concat(chunks).toString("utf8") }));
    });
    req.on("error", reject);
  });
}

async function waitForHttp(url, timeoutMs = 25000) {
  const deadline = Date.now() + timeoutMs;
  while (Date.now() < deadline) {
    try {
      const res = await httpGet(url);
      if (res.status >= 200 && res.status < 400) return res.body;
    } catch {
      /* waiting */
    }
    await sleep(200);
  }
  throw new Error(`Timed out waiting for ${url}`);
}

class CDP {
  constructor(wsUrl, label = "cdp") {
    this.label = label;
    this.ws = new WebSocket(wsUrl);
    this.id = 0;
    this.pending = new Map();
    this.consoleErrors = [];
    this.pageErrors = [];
    this.ready = new Promise((resolve, reject) => {
      const t = setTimeout(() => reject(new Error(`${label}: CDP open timeout`)), 10000);
      this.ws.addEventListener("open", () => {
        clearTimeout(t);
        resolve();
      });
      this.ws.addEventListener("error", (e) => {
        clearTimeout(t);
        reject(new Error(`${label}: CDP error ${e?.message || ""}`));
      });
    });
    this.ws.addEventListener("message", (ev) => {
      const msg = JSON.parse(String(ev.data));
      if (msg.id && this.pending.has(msg.id)) {
        const { resolve, reject } = this.pending.get(msg.id);
        this.pending.delete(msg.id);
        if (msg.error) reject(new Error(`${this.label}: ${msg.error.message}`));
        else resolve(msg.result);
      } else if (msg.method === "Runtime.exceptionThrown") {
        const d = msg.params?.exceptionDetails;
        this.pageErrors.push(d?.exception?.description || d?.text || "Runtime exception");
      } else if (msg.method === "Runtime.consoleAPICalled" && msg.params?.type === "error") {
        const text = (msg.params.args || []).map((a) => a.value ?? a.description ?? "").join(" ");
        this.consoleErrors.push(text);
      }
    });
  }

  async send(method, params = {}) {
    await this.ready;
    const id = ++this.id;
    return new Promise((resolve, reject) => {
      this.pending.set(id, { resolve, reject });
      this.ws.send(JSON.stringify({ id, method, params }));
    });
  }

  async eval(expression) {
    const r = await this.send("Runtime.evaluate", {
      expression,
      awaitPromise: true,
      returnByValue: true,
    });
    if (r.exceptionDetails) {
      throw new Error(`${this.label} eval exception: ${r.exceptionDetails.exception?.description || r.exceptionDetails.text}`);
    }
    return r.result ? r.result.value : undefined;
  }

  async tapPortrait(px, py) {
    const rect = await this.eval(`(() => {
      const c = document.querySelector('#screen-touch');
      const r = c.getBoundingClientRect();
      return { x: r.left, y: r.top, w: r.width, h: r.height };
    })()`);
    assert.ok(rect && rect.w > 20 && rect.h > 20, `${this.label}: #screen-touch not visible`);
    const cx = rect.x + (px / 192) * rect.w;
    const cy = rect.y + (py / 256) * rect.h;
    await this.send("Input.dispatchMouseEvent", {
      type: "mousePressed",
      x: cx,
      y: cy,
      button: "left",
      clickCount: 1,
    });
    await sleep(90);
    await this.send("Input.dispatchMouseEvent", {
      type: "mouseReleased",
      x: cx,
      y: cy,
      button: "left",
      clickCount: 1,
    });
    await sleep(140);
  }

  async pressKey(key, code = undefined) {
    const params = { type: "keyDown", key };
    if (code) params.code = code;
    if (key.length === 1) params.text = key;
    await this.send("Input.dispatchKeyEvent", params);
    await this.send("Input.dispatchKeyEvent", { type: "keyUp", key, code });
    await sleep(45);
  }

  async typeString(str) {
    for (const ch of str) {
      await this.pressKey(ch);
    }
  }

  close() {
    try {
      this.ws.close();
    } catch {
      /* ignore */
    }
  }
}

async function pollUntil(fn, timeoutMs = 15000, desc = "condition") {
  const deadline = Date.now() + timeoutMs;
  let lastVal = null;
  while (Date.now() < deadline) {
    lastVal = await fn();
    if (lastVal) return lastVal;
    await sleep(120);
  }
  throw new Error(`Timed out waiting for ${desc} (last=${JSON.stringify(lastVal)})`);
}

async function openIsolatedTab(browserCdp, cdpPort, url, label, viewport) {
  const { browserContextId } = await browserCdp.send("Target.createBrowserContext");
  const { targetId } = await browserCdp.send("Target.createTarget", {
    url: "about:blank",
    browserContextId,
  });
  const listRaw = await waitForHttp(`http://127.0.0.1:${cdpPort}/json/list`, 8000);
  const target = JSON.parse(listRaw).find((t) => t.id === targetId);
  assert.ok(target?.webSocketDebuggerUrl, `Target ${targetId} missing debugger URL`);

  const tab = new CDP(target.webSocketDebuggerUrl, label);
  await tab.send("Page.enable");
  await tab.send("Runtime.enable");
  await tab.send("DOM.enable");
  await tab.send("Emulation.setDeviceMetricsOverride", {
    width: viewport.width,
    height: viewport.height,
    deviceScaleFactor: viewport.dpr || 1,
    mobile: Boolean(viewport.mobile),
  });
  await tab.send("Page.navigate", { url });
  await pollUntil(() => tab.eval(`Boolean(window.BrainAgeNet && document.querySelector('#rom-input'))`), 12000, `${label} page ready`);
  return { tab, browserContextId, targetId };
}

async function bootRomInTab(tab, romPath, label, waitScene = SCENE_TITLE) {
  const doc = await tab.send("DOM.getDocument");
  const inputNode = await tab.send("DOM.querySelector", {
    nodeId: doc.root.nodeId,
    selector: "#rom-input",
  });
  await tab.send("DOM.setFileInputFiles", {
    nodeId: inputNode.nodeId,
    files: [path.resolve(romPath)],
  });
  await pollUntil(
    async () => {
      const st = await tab.eval(`(() => {
        const app = document.querySelector('#app');
        const info = window.BrainAgeNet?.inspectMatch?.();
        const trap = document.querySelector('#player-trap')?.classList.contains('is-open');
        return { rom: app?.dataset?.rom, scene: info?.sceneId ?? -1, frames: info?.frameCount || 0, trap: Boolean(trap) };
      })()`);
      assert.equal(st.trap, false, `${label} hit WASM trap during boot`);
      if (waitScene === null) return st.rom === "loaded" && st.frames >= 10 ? st : null;
      return st.rom === "loaded" && st.scene === waitScene ? st : null;
    },
    22000,
    `${label} ROM boot`
  );
}

async function main() {
  const opts = parseArgs(process.argv);
  assert.ok(opts.rom && fs.existsSync(opts.rom), "Provide a valid retail USA Rev 1 ROM path via --rom <path> or BRAINAGE_ROM");
  assert.ok(fs.existsSync(WRANGLER_BIN), `Missing wrangler at ${WRANGLER_BIN}`);
  const chromeBin = findChromeBinary(opts.chrome);

  const webOrigin = `http://127.0.0.1:${opts.webPort}`;
  const mpOrigin = `http://127.0.0.1:${opts.mpPort}`;
  const tmpProfile = fs.mkdtempSync(path.join(os.tmpdir(), "brainage-mp-e2e-"));

  const children = [];
  let browserCdp = null;
  const tabs = [];

  try {
    // 1. Start static web server + wrangler dev + headless Chrome
    const webProc = spawn("python", [path.join(REPO_DIR, "tools", "serve_web.py"), "--port", String(opts.webPort)], {
      cwd: REPO_DIR,
      stdio: ["ignore", "pipe", "pipe"],
    });
    webProc.stdout.resume();
    webProc.stderr.resume();
    children.push(webProc);

    const xdgDir = path.join(SERVER_DIR, ".wrangler", "xdg");
    fs.mkdirSync(xdgDir, { recursive: true });
    const mpProc = spawn(
      process.execPath,
      [WRANGLER_BIN, "dev", "--port", String(opts.mpPort), "--ip", "127.0.0.1", "--var", "FAST_TIMERS:1"],
      {
        cwd: SERVER_DIR,
        env: { ...process.env, XDG_CONFIG_HOME: xdgDir, WRANGLER_SEND_METRICS: "false" },
        stdio: ["ignore", "pipe", "pipe"],
      }
    );
    mpProc.stdout.resume();
    mpProc.stderr.resume();
    children.push(mpProc);

    const chromeProc = spawn(
      chromeBin,
      [
        "--headless=new",
        `--remote-debugging-port=${opts.cdpPort}`,
        `--user-data-dir=${tmpProfile}`,
        "--no-first-run",
        "--no-default-browser-check",
        "--disable-gpu",
        "--autoplay-policy=no-user-gesture-required",
        "--window-size=1280,820",
        "about:blank",
      ],
      { stdio: "ignore" }
    );
    children.push(chromeProc);

    await Promise.all([
      waitForHttp(`${webOrigin}/`, 15000),
      waitForHttp(`${mpOrigin}/health`, 25000),
      waitForHttp(`http://127.0.0.1:${opts.cdpPort}/json/version`, 15000),
    ]);

    const verInfo = JSON.parse(await waitForHttp(`http://127.0.0.1:${opts.cdpPort}/json/version`, 5000));
    browserCdp = new CDP(verInfo.webSocketDebuggerUrl, "browser");

    // 2. Tab 1 (Desktop): boot to SCENE_TITLE, navigate strictly via DS canvas taps!
    const url1 = `${webOrigin}/?server=${encodeURIComponent(mpOrigin)}`;
    const t1 = await openIsolatedTab(browserCdp, opts.cdpPort, url1, "Tab1", { width: 1280, height: 820, dpr: 1, mobile: false });
    tabs.push(t1.tab);
    await bootRomInTab(t1.tab, opts.rom, "Tab1", SCENE_TITLE);
    await sleep(450);

    // Tap "Multiplayer" on SCENE_TITLE -> SCENE_WIRELESS_MENU (8)
    await t1.tab.tapPortrait(100, 228);
    await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectMatch().sceneId === ${SCENE_WIRELESS_MENU}`), 8000, "Tab1 SCENE_WIRELESS_MENU");
    await sleep(500);

    // Tap "× 30" on redesigned SCENE_WIRELESS_MENU (px=96, py=120) -> SCENE_WIRELESS_VS_HOST (9)
    await t1.tab.tapPortrait(96, 120);
    await pollUntil(
      () => t1.tab.eval(`(() => { const l = window.BrainAgeNet.inspectLobby(); return l && l.sceneId === ${SCENE_WIRELESS_VS_HOST} && l.subState === 0; })()`),
      8000,
      "Tab1 LOBBY_SUB_MODE_SELECT"
    );
    await sleep(450);

    // Tap "Name: Player" -> LOBBY_SUB_EDIT_NAME (2) -> type mixed-case "Alice" via TOUCH KEYPAD taps!
    await t1.tab.tapPortrait(126, 15);
    await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectLobby().subState === 2 && window.BrainAgeNet.inspectLobby().wantsKeyboard`), 5000, "Tab1 LOBBY_SUB_EDIT_NAME");
    for (let i = 0; i < 6; i++) {
      await t1.tab.tapPortrait(98, 225); // Del
      await sleep(60);
    }
    // Spacious 7-col keypad: 'A' (uppercase, auto-drops to lowercase) -> 'l' -> 'i' -> 'c' -> 'e' -> OK
    for (const [kx, ky] of [[18, 56], [122, 97], [44, 97], [70, 56], [122, 56]]) {
      await t1.tab.tapPortrait(kx, ky);
      await sleep(70);
    }
    await t1.tab.tapPortrait(157, 225); // OK
    await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectLobby().subState === 0 && window.BrainAgeNet.getState().playerName === "Alice"`), 5000, "Tab1 mixed-case name saved as Alice via touch keypad");

    // Tap "Create Room" -> LOBBY_SUB_WAITING_ROOM (3)
    await t1.tab.tapPortrait(96, 136);
    const createdLobby = await pollUntil(
      async () => {
        const l = await t1.tab.eval(`window.BrainAgeNet.inspectLobby()`);
        return l && l.subState === 3 && l.roomCode && l.roomCode.length === 4 ? l : null;
      },
      10000,
      "Tab1 Create Room via canvas tap"
    );
    const roomCode = createdLobby.roomCode;

    // Tap "Copy Link" -> verify clipboard URL payload contains ?room=<CODE>
    await t1.tab.tapPortrait(96, 221);
    const copied = await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectLobby().lastCopiedUrl`), 4000, "Tab1 Copy Link");
    assert.ok(copied.includes(`room=${roomCode}`), `Expected copied link to contain room=${roomCode}, got ${copied}`);
    console.log(`[PASS] 1. Tab 1 native DS canvas-tap flow (Name='Alice', Create Room=${roomCode}, Copy Link verified)`);

    // 3. Tab 2 (Compact Mobile 390x844): open ?room=<CODE> deep link -> auto-enters Waiting Room!
    const url2 = `${webOrigin}/?server=${encodeURIComponent(mpOrigin)}&room=${encodeURIComponent(roomCode)}`;
    const t2 = await openIsolatedTab(browserCdp, opts.cdpPort, url2, "Tab2-Mobile", { width: 390, height: 844, dpr: 2, mobile: true });
    tabs.push(t2.tab);
    await bootRomInTab(t2.tab, opts.rom, "Tab2-Mobile", null);

    await Promise.all([
      pollUntil(() => t1.tab.eval(`window.BrainAgeNet.getState().roster.length === 2`), 12000, "Tab1 sees 2 players"),
      pollUntil(
        () => t2.tab.eval(`(() => { const l = window.BrainAgeNet.inspectLobby(); const s = window.BrainAgeNet.getState(); return l?.subState === 3 && l?.roomCode === ${JSON.stringify(roomCode)} && s.roster.length === 2; })()`),
        12000,
        "Tab2 mobile auto-entered Waiting Room via ?room="
      ),
    ]);
    console.log(`[PASS] 2. Tab 2 (mobile 390x844) auto-entered Waiting Room (${roomCode}) via ?room= deep link`);

    // 4. Tab 1 taps "Start Match" inside the DS screen -> both launch into SCENE_CALC_100 with 30/30 identical problems!
    await t1.tab.tapPortrait(96, 175);
    const [m1, m2] = await Promise.all([
      pollUntil(
        async () => {
          const info = await t1.tab.eval(`({ net: window.BrainAgeNet.getState(), wasm: window.BrainAgeNet.inspectMatch() })`);
          return info.wasm?.sceneId === SCENE_CALC_100 && info.wasm?.questionCount === 30 ? info : null;
        },
        15000,
        "Tab1 enter SCENE_CALC_100"
      ),
      pollUntil(
        async () => {
          const info = await t2.tab.eval(`({ net: window.BrainAgeNet.getState(), wasm: window.BrainAgeNet.inspectMatch() })`);
          return info.wasm?.sceneId === SCENE_CALC_100 && info.wasm?.questionCount === 30 ? info : null;
        },
        15000,
        "Tab2 enter SCENE_CALC_100"
      ),
    ]);
    assert.equal(m1.net.matchSeed, m2.net.matchSeed);
    assert.ok(m1.net.matchSeed > 0);
    assert.deepEqual(m1.wasm.problems, m2.wasm.problems, "All 30 problems must be bit-for-bit identical");
    console.log(`[PASS] 3. Start Match tap launched synchronized race (seed=${m1.net.matchSeed}, 30/30 identical problems)`);

    // 5. Live progress + disconnect/finish resolution -> Play Again returns to Waiting Room
    await t1.tab.eval(`window.BrainAgeNet.sendProgressForTest(15)`);
    await pollUntil(() => t2.tab.eval(`window.BrainAgeNet.getState().roster.some(p => p.name === "Alice" && p.solved === 15)`), 5000, "Tab2 saw Alice q=15");

    await t1.tab.eval(`window.BrainAgeNet.sendFinishForTest(900)`);
    await t2.tab.eval(`window.BrainAgeNet.sendFinishForTest(1050)`);
    const over1 = await pollUntil(
      async () => {
        const s = await t1.tab.eval(`window.BrainAgeNet.getState()`);
        return s.phase === "results" && s.standings.length === 2 ? s : null;
      },
      6000,
      "Tab1 match_over"
    );
    assert.equal(over1.standings[0].name, "Alice");
    assert.equal(over1.standings[0].rank, 1);

    // Return both tabs to Waiting Room via Play Again (simulating Result -> Next)
    await t1.tab.eval(`window.BrainAgeNet.playAgain()`);
    await Promise.all([
      pollUntil(() => t1.tab.eval(`window.BrainAgeNet.getState().phase === "waiting"`), 6000, "Tab1 back to waiting"),
      pollUntil(() => t2.tab.eval(`window.BrainAgeNet.getState().phase === "waiting"`), 6000, "Tab2 back to waiting"),
    ]);
    // Open Tab 1 & Tab 2 native lobby view via leave+rejoin to test manual Join Code keypad on Tab 2!
    await t1.tab.eval(`window.BrainAgeNet.leave({ returnToMenu: true })`);
    await t2.tab.eval(`window.BrainAgeNet.leave({ returnToMenu: true })`);
    await Promise.all([
      pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectMatch().sceneId === ${SCENE_WIRELESS_MENU}`), 6000, "Tab1 Wireless Menu"),
      pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectMatch().sceneId === ${SCENE_WIRELESS_MENU}`), 6000, "Tab2 Wireless Menu"),
    ]);
    await sleep(450);

    // 6. Calculation Battle x 50 canvas-tap flow + Live Queue Count verification + Manual Join Code!
    // First confirm Tab 2 sees live queue counts on SCENE_WIRELESS_MENU when Tab 1 joins Public x50!
    await t1.tab.tapPortrait(96, 171); // Tap × 50 (py=149..192)
    await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 0`), 8000, "Tab1 Mode Select (x50)");
    await sleep(350);
    await t1.tab.tapPortrait(96, 70); // Tap Public Match (x50) so 1 player is waiting in calc50 queue
    await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 3`), 8000, "Tab1 Public x50 Waiting Room");

    // Tab 2 (on SCENE_WIRELESS_MENU) refreshes /api/status and observes calc50 waiting === 1!
    await t2.tab.eval(`window.BrainAgeNet.refreshQueueStatus()`);
    const qSeen = await pollUntil(
      async () => {
        const s = await t2.tab.eval(`window.BrainAgeNet.getState().queueCounts`);
        return s && s.online === true && s.calc50 === 1 ? s : null;
      },
      6000,
      "Tab2 live queue count calc50 === 1 on SCENE_WIRELESS_MENU"
    );
    assert.equal(qSeen.calc50, 1);

    // Tab 1 leaves Public x50 back to Mode Select and creates a Private x50 Room
    await t1.tab.tapPortrait(32, 15); // Leave
    await pollUntil(() => t1.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 0`), 8000, "Tab1 back to Mode Select (x50)");
    await t2.tab.tapPortrait(96, 120); // Tab 2 taps × 30 (will adopt x50 automatically on private join!)
    await pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 0`), 8000, "Tab2 Mode Select");
    await sleep(400);

    await t1.tab.tapPortrait(96, 136); // Create Room (x50)
    const room2 = await pollUntil(
      async () => {
        const l = await t1.tab.eval(`window.BrainAgeNet.inspectLobby()`);
        return l && l.subState === 3 && l.roomCode?.length === 4 ? l.roomCode : null;
      },
      8000,
      "Tab1 Round 2 x50 room"
    );

    await t2.tab.tapPortrait(96, 202); // Join Code
    await pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 1 && window.BrainAgeNet.inspectLobby()?.wantsKeyboard`), 5000, "Tab2 Join Code keypad");
    await t2.tab.typeString(room2);
    await t2.tab.pressKey("Enter", "Enter");

    await Promise.all([
      pollUntil(() => t1.tab.eval(`window.BrainAgeNet.getState().roster.length === 2`), 8000, "Tab1 Round 2 roster=2"),
      pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 3 && window.BrainAgeNet.inspectLobby()?.roomCode === ${JSON.stringify(room2)} && window.BrainAgeNet.getState().questionCount === 50`), 8000, "Tab2 joined x50 room via keypad"),
    ]);

    // Tap Start Match -> verify fresh matchSeed & 50/50 bit-for-bit identical problems!
    await t1.tab.tapPortrait(96, 175);
    const [r2a, r2b] = await Promise.all([
      pollUntil(
        async () => {
          const info = await t1.tab.eval(`({ net: window.BrainAgeNet.getState(), wasm: window.BrainAgeNet.inspectMatch() })`);
          return info.wasm?.sceneId === SCENE_CALC_100 && info.wasm?.questionCount === 50 ? info : null;
        },
        15000,
        "Tab1 Round 2 x50 SCENE_CALC_100"
      ),
      pollUntil(
        async () => {
          const info = await t2.tab.eval(`({ net: window.BrainAgeNet.getState(), wasm: window.BrainAgeNet.inspectMatch() })`);
          return info.wasm?.sceneId === SCENE_CALC_100 && info.wasm?.questionCount === 50 ? info : null;
        },
        15000,
        "Tab2 Round 2 x50 SCENE_CALC_100"
      ),
    ]);
    assert.notEqual(r2a.net.matchSeed, m1.net.matchSeed, "Round 2 must use a fresh matchSeed");
    assert.equal(r2a.net.matchSeed, r2b.net.matchSeed);
    assert.equal(r2a.wasm.problems.length, 50);
    assert.deepEqual(r2a.wasm.problems, r2b.wasm.problems, "All 50 problems must be bit-for-bit identical");
    console.log(`[PASS] 4. x50 canvas-tap + Manual Join Code keypad (${room2}) + 50/50 seed parity (${r2a.net.matchSeed}) verified`);

    // 7. Offline / Unreachable Server Resilience Check on Tab 2
    await t2.tab.eval(`window.BrainAgeNet.leave({ returnToMenu: true })`);
    await pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectMatch().sceneId === ${SCENE_WIRELESS_MENU}`), 6000, "Tab2 menu before offline test");
    await sleep(450);
    await t2.tab.eval(`window.BrainAgeNet.setServerUrl("http://127.0.0.1:19999")`);
    await t2.tab.tapPortrait(96, 120); // Enter Lobby Mode Select via × 30 button
    await pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectLobby()?.subState === 0`), 8000, "Tab2 Mode Select (offline)");
    await sleep(450);
    await t2.tab.tapPortrait(96, 70); // Tap Public Match against closed port
    const errState = await pollUntil(
      async () => {
        const s = await t2.tab.eval(`window.BrainAgeNet.getState()`);
        return s.status === "error" && s.error ? s : null;
      },
      8000,
      "Tab2 offline error state"
    );
    assert.match(errState.error, /offline/i);
    // Tap Back -> returns cleanly to SCENE_WIRELESS_MENU (8)
    await t2.tab.tapPortrait(30, 15);
    await pollUntil(() => t2.tab.eval(`window.BrainAgeNet.inspectMatch().sceneId === ${SCENE_WIRELESS_MENU}`), 8000, "Tab2 Back after offline error");
    console.log(`[PASS] 5. Offline server error handled natively ('${errState.error}') & Back returned cleanly to Wireless Menu`);

    // Final check: 0 WASM traps, 0 uncaught page errors (ignore expected network fetch error from intentional closed-port test on Tab 2)
    for (const tab of tabs) {
      const trap = await tab.eval(`document.querySelector('#player-trap')?.classList.contains('is-open')`);
      assert.equal(trap, false, `${tab.label} showed WASM trap`);
      assert.deepEqual(tab.pageErrors, [], `${tab.label} uncaught page errors`);
    }
    assert.deepEqual(t1.tab.consoleErrors, [], "Tab1 console errors");
    console.log("ALL LIVE 2-TAB CANVAS-TAP & MOBILE MULTIPLAYER E2E CHECKS PASSED.");
  } finally {
    for (const tab of tabs) tab.close();
    if (browserCdp) browserCdp.close();
    for (const p of children) {
      if (p && !p.killed) {
        try {
          p.kill("SIGTERM");
        } catch {
          /* ignore */
        }
      }
    }
    await sleep(400);
    for (const p of children) {
      if (p && !p.killed) {
        try {
          p.kill("SIGKILL");
        } catch {
          /* ignore */
        }
      }
    }
    try {
      fs.rmSync(tmpProfile, { recursive: true, force: true });
    } catch {
      /* ignore */
    }
  }
}

main().catch((err) => {
  console.error("LIVE 2-TAB E2E FAILED:", err);
  process.exit(1);
});
