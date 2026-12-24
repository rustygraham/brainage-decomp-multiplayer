#!/usr/bin/env node
/**
 * GitHub Pages Subpath Compatibility & UI Regression E2E Verification (`/<repo>/`).
 *
 * Serves `web/` under `/brainage-multiplayer/` using `tools/serve_web.py` and
 * spawns local `wrangler dev` for live `/api/feedback` + `/api/status`, then asserts:
 *   1. 0 HTTP 4xx/5xx responses (0 404s), 0 network failures, 0 console errors, 0 exceptions
 *   2. Service Worker registers cleanly under `/brainage-multiplayer/` scope
 *   3. ROM boots cleanly to SCENE_TITLE (3) under the subpath
 *   4. Quickbar has Feedback button (in place of Light/Dark) and NO #btn-theme
 *   5. Quick accidental taps (< 100ms) on ALL quickbar buttons never activate them
 *   6. Press-and-hold Handedness switches to Left-Handed with BOTH screens right-side-up,
 *      writing screen on the LEFT, and a real touch tap on the Left-Handed touch screen
 *      entering SCENE_WIRELESS_MENU (8) accurately
 *   7. Press-and-hold Settings opens Settings and Light/Dark theme toggles inside Settings
 *   8. Press-and-hold Feedback opens the Ceramic Frost Feedback modal, submits to live
 *      POST /api/feedback (200 OK), and verifies persistence via admin GET /api/feedback
 *   9. Compact mobile (390x844) layout + Feedback modal fit cleanly with zero horizontal overflow
 *
 * Optional: pass `--renders-dir <dir>` to export the 4 V2-M4.8 inspection PNGs.
 */

import assert from "node:assert/strict";
import fs from "node:fs";
import http from "node:http";
import os from "node:os";
import path from "node:path";
import { spawn } from "node:child_process";
import { fileURLToPath } from "node:url";

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const REPO_ROOT = path.resolve(__dirname, "..");
const SERVER_DIR = path.join(REPO_ROOT, "server");
const WRANGLER_BIN = path.join(SERVER_DIR, "node_modules", "wrangler", "bin", "wrangler.js");
const SCENE_TITLE = 3;
const SCENE_WIRELESS_MENU = 8;
const ADMIN_KEY = "subpath-e2e-admin-key";

function parseArgs(argv) {
  const out = {
    rom: null,
    port: 18082,
    mpPort: 18788,
    cdpPort: 19232,
    basePath: "/brainage-multiplayer/",
    rendersDir: null,
  };
  for (let i = 2; i < argv.length; i++) {
    const a = argv[i];
    if (a === "--rom" && argv[i + 1]) out.rom = argv[++i];
    else if (a === "--port" && argv[i + 1]) out.port = Number(argv[++i]);
    else if (a === "--mp-port" && argv[i + 1]) out.mpPort = Number(argv[++i]);
    else if (a === "--cdp-port" && argv[i + 1]) out.cdpPort = Number(argv[++i]);
    else if (a === "--base-path" && argv[i + 1]) out.basePath = argv[++i];
    else if (a === "--renders-dir" && argv[i + 1]) out.rendersDir = argv[++i];
  }
  return out;
}

function findChromeBinary() {
  const candidates =
    process.platform === "win32"
      ? [
          process.env.CHROME_PATH,
          "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
          "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe",
          "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
          "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
        ]
      : [
          process.env.CHROME_PATH,
          "/usr/bin/google-chrome",
          "/usr/bin/chromium",
          "/usr/bin/chromium-browser",
        ];
  for (const p of candidates) {
    if (p && fs.existsSync(p)) return p;
  }
  throw new Error("Could not locate Chrome/Chromium/Edge binary");
}

function sleep(ms) {
  return new Promise((r) => setTimeout(r, ms));
}

function httpGetText(url) {
  return new Promise((resolve, reject) => {
    const req = http.get(url, (res) => {
      let data = "";
      res.setEncoding("utf8");
      res.on("data", (c) => {
        data += c;
      });
      res.on("end", () => {
        if (res.statusCode && res.statusCode >= 200 && res.statusCode < 400) resolve(data);
        else reject(new Error(`HTTP ${res.statusCode} for ${url}`));
      });
    });
    req.on("error", reject);
  });
}

async function waitForHttp(url, timeoutMs = 25000) {
  const deadline = Date.now() + timeoutMs;
  while (Date.now() < deadline) {
    try {
      return await httpGetText(url);
    } catch {
      await sleep(150);
    }
  }
  throw new Error(`Timed out waiting for ${url}`);
}

class CDP {
  constructor(wsUrl) {
    this.ws = new WebSocket(wsUrl);
    this.nextId = 1;
    this.pending = new Map();
    this.listeners = new Map();
    this.ready = new Promise((resolve, reject) => {
      this.ws.addEventListener("open", () => resolve());
      this.ws.addEventListener("error", (e) => reject(e));
    });
    this.ws.addEventListener("message", (ev) => {
      const msg = JSON.parse(String(ev.data));
      if (msg.id && this.pending.has(msg.id)) {
        const { resolve, reject } = this.pending.get(msg.id);
        this.pending.delete(msg.id);
        if (msg.error) reject(new Error(msg.error.message || JSON.stringify(msg.error)));
        else resolve(msg.result);
      } else if (msg.method && this.listeners.has(msg.method)) {
        for (const fn of this.listeners.get(msg.method)) fn(msg.params || {});
      }
    });
  }
  on(method, fn) {
    if (!this.listeners.has(method)) this.listeners.set(method, []);
    this.listeners.get(method).push(fn);
  }
  async send(method, params = {}) {
    await this.ready;
    const id = this.nextId++;
    return new Promise((resolve, reject) => {
      this.pending.set(id, { resolve, reject });
      this.ws.send(JSON.stringify({ id, method, params }));
    });
  }
  async eval(expression) {
    const res = await this.send("Runtime.evaluate", {
      expression,
      awaitPromise: true,
      returnByValue: true,
    });
    if (res.exceptionDetails) {
      throw new Error(res.exceptionDetails.exception?.description || res.exceptionDetails.text);
    }
    return res.result?.value;
  }
  async saveScreenshot(filePath) {
    const res = await this.send("Page.captureScreenshot", { format: "png" });
    fs.writeFileSync(filePath, Buffer.from(res.data, "base64"));
  }
  close() {
    try {
      this.ws.close();
    } catch {
      /* ignore */
    }
  }
}

async function pollUntil(fn, timeoutMs, label) {
  const deadline = Date.now() + timeoutMs;
  while (Date.now() < deadline) {
    const v = await fn();
    if (v) return v;
    await sleep(120);
  }
  throw new Error(`Timed out waiting for: ${label}`);
}

async function getCenter(cdp, selector) {
  const box = await cdp.eval(`(() => {
    const el = document.querySelector(${JSON.stringify(selector)});
    if (!el) return null;
    const r = el.getBoundingClientRect();
    return { x: r.left + r.width / 2, y: r.top + r.height / 2, w: r.width, h: r.height };
  })()`);
  assert.ok(box && box.w > 0 && box.h > 0, `Element ${selector} not visible`);
  return box;
}

async function pressMouse(cdp, x, y, holdMs) {
  await cdp.send("Input.dispatchMouseEvent", {
    type: "mouseMoved",
    x,
    y,
    button: "none",
    buttons: 0,
  });
  await cdp.send("Input.dispatchMouseEvent", {
    type: "mousePressed",
    x,
    y,
    button: "left",
    buttons: 1,
    clickCount: 1,
  });
  await sleep(holdMs);
  await cdp.send("Input.dispatchMouseEvent", {
    type: "mouseReleased",
    x,
    y,
    button: "left",
    buttons: 0,
    clickCount: 1,
  });
}

async function quickTapElement(cdp, selector) {
  const pt = await getCenter(cdp, selector);
  await pressMouse(cdp, pt.x, pt.y, 60);
  await sleep(120);
}

async function holdElement(cdp, selector, holdMs = 460) {
  const pt = await getCenter(cdp, selector);
  await pressMouse(cdp, pt.x, pt.y, holdMs);
  await sleep(180);
}

async function sampleOrientationMetrics(cdp) {
  return cdp.eval(`(() => {
    const topCanvas = document.querySelector("#screen-top");
    const touchCanvas = document.querySelector("#screen-touch");
    const topRect = document.querySelector("#page-top").getBoundingClientRect();
    const touchRect = document.querySelector("#page-touch").getBoundingClientRect();

    function analyzeCanvas(c) {
      const ctx = c.getContext("2d");
      const { width, height } = c;
      const data = ctx.getImageData(0, 0, width, height).data;
      // Compute luminance profile for top quarter vs bottom quarter + warm header pixels
      let topOrange = 0;
      let botOrange = 0;
      let topDark = 0;
      let botDark = 0;
      const bandH = Math.floor(height * 0.25);
      for (let y = 0; y < height; y++) {
        const inTop = y < bandH;
        const inBot = y >= height - bandH;
        if (!inTop && !inBot) continue;
        for (let x = 0; x < width; x++) {
          const i = (y * width + x) * 4;
          const r = data[i], g = data[i + 1], b = data[i + 2];
          // Brain Age title header / logo warm orange-yellow or dark ink
          const isOrange = r > 180 && g > 70 && b < 90 && (r - b) > 100;
          const isDark = (r + g + b) < 380;
          if (inTop) {
            if (isOrange) topOrange++;
            if (isDark) topDark++;
          } else {
            if (isOrange) botOrange++;
            if (isDark) botDark++;
          }
        }
      }
      // Compute tiny 16x16 grayscale fingerprint for exact right-side-up comparison
      const fp = [];
      for (let gy = 0; gy < 16; gy++) {
        const sy = Math.floor(((gy + 0.5) / 16) * height);
        for (let gx = 0; gx < 16; gx++) {
          const sx = Math.floor(((gx + 0.5) / 16) * width);
          const idx = (sy * width + sx) * 4;
          fp.push(Math.round((data[idx] + data[idx + 1] + data[idx + 2]) / 3));
        }
      }
      return { width, height, topOrange, botOrange, topDark, botDark, fp };
    }

    return {
      layout: document.querySelector("#app").dataset.layout,
      topLeft: topRect.left,
      touchLeft: touchRect.left,
      top: analyzeCanvas(topCanvas),
      touch: analyzeCanvas(touchCanvas),
    };
  })()`);
}

function fingerprintDiff(a, b, flipped180 = false) {
  let sum = 0;
  for (let i = 0; i < a.length; i++) {
    const bi = flipped180 ? b.length - 1 - i : i;
    sum += Math.abs(a[i] - b[bi]);
  }
  return sum / a.length;
}

async function main() {
  const opts = parseArgs(process.argv);
  if (!opts.rom || !fs.existsSync(opts.rom)) {
    throw new Error("Usage: node tools/verify_subpath_e2e.mjs --rom <path-to-usa-rev1.nds>");
  }
  const chromeBin = findChromeBinary();
  const basePath = opts.basePath.endsWith("/") ? opts.basePath : `${opts.basePath}/`;
  const mpUrl = `http://127.0.0.1:${opts.mpPort}`;
  const pageUrl = `http://127.0.0.1:${opts.port}${basePath}?server=${encodeURIComponent(mpUrl)}`;
  const tmpProfile = fs.mkdtempSync(path.join(os.tmpdir(), "brainage-subpath-"));
  const children = [];
  let cdp = null;

  if (opts.rendersDir) {
    fs.mkdirSync(opts.rendersDir, { recursive: true });
  }

  try {
    const webProc = spawn(
      process.platform === "win32" ? "python" : "python3",
      [path.join(REPO_ROOT, "tools", "serve_web.py"), "--port", String(opts.port), "--base-path", basePath],
      { cwd: REPO_ROOT, stdio: ["ignore", "pipe", "pipe"] }
    );
    webProc.stdout.resume();
    webProc.stderr.resume();
    children.push(webProc);

    assert.ok(fs.existsSync(WRANGLER_BIN), `Missing wrangler at ${WRANGLER_BIN}`);
    const xdgDir = path.join(SERVER_DIR, ".wrangler", "xdg");
    fs.mkdirSync(xdgDir, { recursive: true });
    const mpProc = spawn(
      process.execPath,
      [
        WRANGLER_BIN,
        "dev",
        "--port",
        String(opts.mpPort),
        "--ip",
        "127.0.0.1",
        "--var",
        "FAST_TIMERS:1",
        "--var",
        `FEEDBACK_ADMIN_KEY:${ADMIN_KEY}`,
      ],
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
      waitForHttp(`http://127.0.0.1:${opts.port}${basePath}`, 15000),
      waitForHttp(`${mpUrl}/health`, 30000),
      waitForHttp(`http://127.0.0.1:${opts.cdpPort}/json/version`, 15000),
    ]);

    const targets = JSON.parse(await waitForHttp(`http://127.0.0.1:${opts.cdpPort}/json/list`, 5000));
    const pageTarget = targets.find((t) => t.type === "page");
    assert.ok(pageTarget && pageTarget.webSocketDebuggerUrl, "Expected headless page target");

    cdp = new CDP(pageTarget.webSocketDebuggerUrl);
    await cdp.send("Page.enable");
    await cdp.send("Runtime.enable");
    await cdp.send("Network.enable");
    await cdp.send("DOM.enable");
    await cdp.send("Emulation.setDeviceMetricsOverride", {
      width: 1280,
      height: 820,
      deviceScaleFactor: 1,
      mobile: false,
    });

    const badResponses = [];
    const failedReqs = [];
    const consoleErrors = [];
    const exceptions = [];

    cdp.on("Network.responseReceived", (p) => {
      const status = p.response?.status || 0;
      const url = p.response?.url || "";
      if (status >= 400 && !url.endsWith("/favicon.ico")) {
        badResponses.push(`${status} ${url}`);
      }
    });
    cdp.on("Network.loadingFailed", (p) => {
      if (!p.canceled) failedReqs.push(`${p.errorText || "failed"} (${p.type || ""})`);
    });
    cdp.on("Runtime.consoleAPICalled", (p) => {
      if (p.type === "error") {
        consoleErrors.push((p.args || []).map((a) => a.value ?? a.description ?? "").join(" "));
      }
    });
    cdp.on("Runtime.exceptionThrown", (p) => {
      exceptions.push(p.exceptionDetails?.exception?.description || p.exceptionDetails?.text || "exception");
    });

    await cdp.send("Page.navigate", { url: pageUrl });
    await pollUntil(
      () => cdp.eval(`Boolean(document.querySelector("#rom-input") && window.BrainAgeNet)`),
      15000,
      "subpath app shell ready"
    );

    // 1. Verify Service Worker registration under subpath scope
    const swScope = await pollUntil(
      () =>
        cdp.eval(
          `(async () => { const regs = await navigator.serviceWorker.getRegistrations(); return regs.length ? regs[0].scope : null; })()`
        ),
      8000,
      "Service Worker registration"
    );
    assert.ok(swScope.endsWith(basePath), `Expected SW scope ending in ${basePath}, got ${swScope}`);

    // 2. Boot ROM via file input under subpath
    const doc = await cdp.send("DOM.getDocument", { depth: -1 });
    const q = await cdp.send("DOM.querySelector", { nodeId: doc.root.nodeId, selector: "#rom-input" });
    await cdp.send("DOM.setFileInputFiles", { nodeId: q.nodeId, files: [path.resolve(opts.rom)] });
    await pollUntil(
      () => cdp.eval(`window.BrainAgeNet?.inspectMatch()?.sceneId === ${SCENE_TITLE}`),
      20000,
      "ROM boot to SCENE_TITLE under subpath"
    );
    // Let title animations settle cleanly
    await sleep(900);

    // 3. Verify quickbar structure (Feedback replaces Light/Dark toggle)
    const qbCheck = await cdp.eval(`({
      hasThemeBtn: Boolean(document.querySelector("#btn-theme")),
      hasFeedbackBtn: Boolean(document.querySelector("#btn-feedback")),
      hasSoundBtn: Boolean(document.querySelector("#btn-sound")),
      hasHandBtn: Boolean(document.querySelector("#btn-hand")),
      hasSettingsBtn: Boolean(document.querySelector("#btn-settings")),
      allQuickbarHold: Array.from(document.querySelectorAll("#player-chrome button")).every((b) => b.classList.contains("icon-btn--hold")),
      quickbarCount: document.querySelectorAll("#player-chrome button").length,
    })`);
    assert.equal(qbCheck.hasThemeBtn, false, "Quickbar Light/Dark button must be removed");
    assert.equal(qbCheck.hasFeedbackBtn, true, "Quickbar Feedback button must be present");
    assert.equal(qbCheck.allQuickbarHold, true, "Every quickbar button must use press-and-hold");
    assert.equal(qbCheck.quickbarCount, 4, "Quickbar must contain 4 balanced buttons");

    // Capture 01_handedness_right.png
    const rightMetrics = await sampleOrientationMetrics(cdp);
    assert.equal(rightMetrics.layout, "book-right");
    assert.ok(
      rightMetrics.topLeft < rightMetrics.touchLeft,
      `Right-handed mode must place reading screen on left (${rightMetrics.topLeft}) and touch on right (${rightMetrics.touchLeft})`
    );
    if (opts.rendersDir) {
      await cdp.saveScreenshot(path.join(opts.rendersDir, "01_handedness_right.png"));
    }

    // 4. Quick-tap rejection on ALL quickbar controls
    const beforeQuickTaps = await cdp.eval(`({
      layout: document.querySelector("#app").dataset.layout,
      soundPressed: document.querySelector("#btn-sound").getAttribute("aria-pressed"),
      settingsOpen: document.querySelector("#settings").dataset.open,
      feedbackOpen: document.querySelector("#feedback-dialog").dataset.open,
    })`);
    await quickTapElement(cdp, "#btn-sound");
    await quickTapElement(cdp, "#btn-feedback");
    await quickTapElement(cdp, "#btn-hand");
    await quickTapElement(cdp, "#btn-settings");
    const afterQuickTaps = await cdp.eval(`({
      layout: document.querySelector("#app").dataset.layout,
      soundPressed: document.querySelector("#btn-sound").getAttribute("aria-pressed"),
      settingsOpen: document.querySelector("#settings").dataset.open,
      feedbackOpen: document.querySelector("#feedback-dialog").dataset.open,
    })`);
    assert.deepEqual(
      afterQuickTaps,
      beforeQuickTaps,
      `Quick accidental taps must NOT activate any quickbar button: ${JSON.stringify(afterQuickTaps)}`
    );

    // Optional capture: 03_quickbar_hold_state.png mid-hold on #btn-feedback
    if (opts.rendersDir) {
      const fbPt = await getCenter(cdp, "#btn-feedback");
      await cdp.send("Input.dispatchMouseEvent", {
        type: "mouseMoved",
        x: fbPt.x,
        y: fbPt.y,
        button: "none",
        buttons: 0,
      });
      await cdp.send("Input.dispatchMouseEvent", {
        type: "mousePressed",
        x: fbPt.x,
        y: fbPt.y,
        button: "left",
        buttons: 1,
        clickCount: 1,
      });
      await sleep(180); // ~55% through 330ms hold ring fill
      const isHolding = await cdp.eval(`document.querySelector("#btn-feedback").classList.contains("is-holding")`);
      assert.equal(isHolding, true, "Feedback quickbar button must show .is-holding mid-hold");
      await cdp.saveScreenshot(path.join(opts.rendersDir, "03_quickbar_hold_state.png"));
      // Release early before threshold so it resets cleanly
      await cdp.send("Input.dispatchMouseEvent", {
        type: "mouseReleased",
        x: fbPt.x,
        y: fbPt.y,
        button: "left",
        buttons: 0,
        clickCount: 1,
      });
      await sleep(160);
      assert.equal(
        await cdp.eval(`document.querySelector("#feedback-dialog").dataset.open`),
        "false",
        "Early release from mid-hold must not open feedback dialog"
      );
    }

    // 5. Press-and-hold Handedness -> Left-Handed right-side-up verification
    const preSwapMetrics = await sampleOrientationMetrics(cdp);
    await holdElement(cdp, "#btn-hand", 460);
    await sleep(500); // wait for layout swap animation to finish
    const leftMetrics = await sampleOrientationMetrics(cdp);
    assert.equal(leftMetrics.layout, "book-left", "Press-and-hold on #btn-hand must switch to book-left");
    assert.ok(
      leftMetrics.touchLeft < leftMetrics.topLeft,
      `Left-handed mode must place touch screen on left (${leftMetrics.touchLeft}) and reading on right (${leftMetrics.topLeft})`
    );
    // Verify BOTH screens remained right-side-up (not rotated 180 deg)
    const topSameDiff = fingerprintDiff(preSwapMetrics.top.fp, leftMetrics.top.fp, false);
    const topFlipDiff = fingerprintDiff(preSwapMetrics.top.fp, leftMetrics.top.fp, true);
    const touchSameDiff = fingerprintDiff(preSwapMetrics.touch.fp, leftMetrics.touch.fp, false);
    const touchFlipDiff = fingerprintDiff(preSwapMetrics.touch.fp, leftMetrics.touch.fp, true);
    assert.ok(
      topSameDiff < 18 && topSameDiff < topFlipDiff / 2,
      `Top screen must remain right-side-up in Left-Handed mode (sameDiff=${topSameDiff.toFixed(1)}, flipDiff=${topFlipDiff.toFixed(1)})`
    );
    assert.ok(
      touchSameDiff < 18 && touchSameDiff < touchFlipDiff / 2,
      `Touch screen must remain right-side-up in Left-Handed mode (sameDiff=${touchSameDiff.toFixed(1)}, flipDiff=${touchFlipDiff.toFixed(1)})`
    );
    assert.ok(
      leftMetrics.top.topOrange > leftMetrics.top.botOrange,
      `Title orange header must remain at TOP of reading screen (topOrange=${leftMetrics.top.topOrange}, botOrange=${leftMetrics.top.botOrange})`
    );
    if (opts.rendersDir) {
      await cdp.saveScreenshot(path.join(opts.rendersDir, "02_handedness_left.png"));
    }

    // 6. Real touch tap on Left-Handed touch screen (bottom-left "Calc. Battle" button) -> SCENE_WIRELESS_MENU (8)
    const calcBtnPt = await cdp.eval(`(() => {
      const r = document.querySelector("#screen-touch").getBoundingClientRect();
      // Portrait Calc. Battle button on SCENE_TITLE is bottom-left: px ~ 52/192, py ~ 228/256
      return { x: r.left + r.width * (52 / 192), y: r.top + r.height * (228 / 256) };
    })()`);
    await pressMouse(cdp, calcBtnPt.x, calcBtnPt.y, 90);
    await pollUntil(
      () => cdp.eval(`window.BrainAgeNet?.inspectMatch()?.sceneId === ${SCENE_WIRELESS_MENU}`),
      8000,
      "Left-handed touch tap enters SCENE_WIRELESS_MENU (8)"
    );

    // 7. Press-and-hold Settings -> toggle Dark & Light theme inside Settings
    await holdElement(cdp, "#btn-settings", 460);
    await pollUntil(
      () => cdp.eval(`document.querySelector("#settings").dataset.open === "true"`),
      3000,
      "Settings opens via press-and-hold"
    );
    await cdp.eval(`document.querySelector("#set-theme-dark").click()`);
    await sleep(100);
    assert.equal(await cdp.eval(`document.querySelector("#app").dataset.theme`), "dark");
    await cdp.eval(`document.querySelector("#set-theme-light").click()`);
    await sleep(100);
    assert.equal(await cdp.eval(`document.querySelector("#app").dataset.theme`), "light");
    await cdp.eval(`document.querySelector("#settings-close").click()`);
    await sleep(220);

    // 8. Press-and-hold Feedback -> render capture + live POST /api/feedback submission
    await holdElement(cdp, "#btn-feedback", 460);
    await pollUntil(
      () => cdp.eval(`document.querySelector("#feedback-dialog").dataset.open === "true"`),
      3000,
      "Feedback modal opens via press-and-hold"
    );
    await sleep(260);
    if (opts.rendersDir) {
      await cdp.saveScreenshot(path.join(opts.rendersDir, "04_feedback_modal.png"));
    }

    const fbUnique = `Subpath E2E feedback check ${Date.now()}`;
    await cdp.eval(`(() => {
      document.querySelector('input[name="fb-category"][value="multiplayer"]').click();
      const msg = document.querySelector("#fb-message");
      msg.value = ${JSON.stringify(fbUnique)};
      msg.dispatchEvent(new Event("input", { bubbles: true }));
      document.querySelector("#fb-contact").value = "@e2e-runner";
      document.querySelector("#fb-submit").click();
    })()`);

    await pollUntil(
      () =>
        cdp.eval(`(() => {
          const s = document.querySelector("#fb-status");
          return !s.hidden && s.dataset.state === "ok" && s.textContent.includes("Thanks!");
        })()`),
      8000,
      "Feedback form shows success confirmation"
    );

    // Verify server persisted the submission with left-handed app info
    const adminListRes = await fetch(`${mpUrl}/api/feedback?format=json&limit=10`, {
      headers: { Authorization: `Bearer ${ADMIN_KEY}` },
    });
    assert.equal(adminListRes.status, 200);
    const adminList = await adminListRes.json();
    const persisted = (adminList.items || []).find((it) => it.message === fbUnique);
    assert.ok(persisted, "Feedback submitted from modal must be persisted in FeedbackDO");
    assert.equal(persisted.category, "multiplayer");
    assert.equal(persisted.appInfo?.handedness, "left");
    assert.equal(persisted.appInfo?.scene, SCENE_WIRELESS_MENU);
    assert.equal(persisted.appInfo?.originHost, "127.0.0.1");
    assert.equal(persisted.appInfo?.clientTag, "byor");

    // 9. Verify compact mobile (390x844) layout & Feedback modal have zero horizontal overflow
    await cdp.send("Emulation.setDeviceMetricsOverride", {
      width: 390,
      height: 844,
      deviceScaleFactor: 2,
      mobile: true,
    });
    await sleep(250);
    const mobileCheck = await cdp.eval(`({
      mode: document.querySelector("#app").dataset.mode,
      overflowX: document.documentElement.scrollWidth > window.innerWidth,
      cardRect: document.querySelector(".feedback-card").getBoundingClientRect().toJSON(),
      vw: window.innerWidth,
    })`);
    assert.equal(mobileCheck.mode, "compact");
    assert.equal(mobileCheck.overflowX, false, "Mobile 390x844 must have zero horizontal overflow");
    assert.ok(mobileCheck.cardRect.right <= mobileCheck.vw + 1, "Feedback modal must fit inside 390px viewport");

    assert.deepEqual(badResponses, [], `Unexpected HTTP >=400 responses: ${badResponses.join("; ")}`);
    assert.deepEqual(failedReqs, [], `Unexpected network failures: ${failedReqs.join("; ")}`);
    assert.deepEqual(consoleErrors, [], `Unexpected console errors: ${consoleErrors.join("; ")}`);
    assert.deepEqual(exceptions, [], `Unexpected exceptions: ${exceptions.join("; ")}`);

    console.log(
      `[PASS] Subpath ${basePath} + V2-M4.8 UI verified: 0 HTTP 404s, 0 console errors, SW scope='${swScope}', Left-Handed right-side-up & touch tap -> SCENE_WIRELESS_MENU, quick-tap rejected, press-and-hold Settings/Theme/Feedback -> POST /api/feedback persisted!`
    );
  } finally {
    if (cdp) cdp.close();
    for (const ch of children) {
      try {
        ch.kill("SIGKILL");
      } catch {
        /* ignore */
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
  console.error("SUBPATH E2E FAILED:", err);
  process.exit(1);
});
