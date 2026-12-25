/**
 * Brain Age · Web — Production Runtime & Ceramic Frost UI Shell (Milestone 4).
 *
 * - Faithful 1:1 production UI (Player View + Developer View, unified closed/open
 *   book shell, single-source Compact Mode, Vision Pro Move Pill, handedness-aware
 *   Concentric Resize Arc, Hold-to-Switch-Hand dorsal icon control, unified Settings).
 * - Live brainage.wasm integration: 59.8261 Hz fixed-timestep pacing, 2D/3D PPU
 *   blitting with POWCNT1 display-swap routing, AudioWorklet PLL sync, opt-in
 *   11,025 Hz MicWorklet, keyboard & high-frequency stylus/touch input, System
 *   Inspector diagnostics, and WASM trap recovery.
 * - Mobile/Tablet/PWA QOL suite: client-side .nds header identification, instant
 *   SRAM flush + unload guard + automatic rolling backups, automatic stylus palm
 *   rejection, bounded getCoalescedEvents() stroke queue, PWA install & offline
 *   service worker, Storage Persistence protection, and Screen Wake Lock.
 */

import {
  EXPECTED_ROM_SHA256,
  EXPECTED_ROM_CODE,
  parseNdsHeader,
} from "./nds-header.js";
import { createBrainAgeNet } from "./net.js";

const net = createBrainAgeNet();
window.BrainAgeNet = net;

/* -------------------------------------------------------------------- utils */
const $ = (sel, root = document) => root.querySelector(sel);
const $$ = (sel, root = document) => Array.from(root.querySelectorAll(sel));
const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
const fmt = (n) => Math.round(n).toLocaleString("en-US");
const fmtBytes = (b) =>
  b >= 1048576
    ? (b / 1048576).toFixed(1) + " MiB"
    : b >= 1024
    ? (b / 1024).toFixed(1) + " KiB"
    : b + " B";
const reducedMotion = () => matchMedia("(prefers-reduced-motion: reduce)").matches;

const STORE_KEY = "brainage.ui.v2";
const store = {
  get() {
    try {
      return JSON.parse(localStorage.getItem(STORE_KEY)) || {};
    } catch {
      return {};
    }
  },
  set(v) {
    try {
      localStorage.setItem(STORE_KEY, JSON.stringify(v));
    } catch {
      /* private mode / quota */
    }
  },
};

/* ---------------------------------------------------------------- constants */
// Fallback GitHub URL used when running locally; auto-derived when hosted on *.github.io.
const DEFAULT_GITHUB_URL = "https://github.com/rustygraham/brainage-decomp-multiplayer";

const DB_NAME = "brainage-web-byor-v1";
const DB_STORE = "blobs";
const KEY_ROM = "rom-nds";
const KEY_ROM_META = "rom-meta";
const KEY_SAV = "save-sram";
const KEY_SAV_BACKUPS = "save-backups";
const MAX_SAV_BACKUPS = 3;

const NDS_W = 256;
const NDS_H = 192;
const DS_HZ = 59.826098;              // Exact Nintendo DS VBlank rate (33.513982 MHz / 560190)
const DS_FRAME_MS = 1000 / DS_HZ;     // 16.71511 ms per DS frame
const MAX_STEPS_PER_RAF = 3;          // Never burst >3 DS frames in one rAF callback
const AUDIO_MAX_CHUNK_FRAMES = 2048;  // Pre-allocated WASM stereo float buffer capacity
const MIC_HEAP_SAMPLES = 1024;
const MAX_TOUCH_QUEUE = 3;            // Bounded coalesced stroke queue depth (low latency, crisp curves)
const SRAM_DEBOUNCE_MS = 250;         // Coalesce multi-sector writes into one atomic IDB flush
const SRAM_MAX_WAIT_MS = 1000;        // Never delay a dirty SRAM flush past 1 s during bursts

// Compact Mode: phones (< 768px width) OR short viewports (< 512px height).
const COMPACT_QUERY = "(max-width: 767.98px), (max-height: 511.98px)";
const DEFAULT_SCALE = 2.0;  // 2.00x default (384x512 per page / 768x512 combined)
const HOLD_MS = 330;        // shared press-and-hold threshold (move pill, resize arc, handedness button)
const SLOP_PX = 8;          // pointer movement allowed while holding before cancelling
const DOUBLE_TAP_MS = 320;
const EDGE_MARGIN = 12;     // minimum breathing margin to stage edge
const PILL_RESERVE = 32;    // bottom clearance for Vision Pro move pill (G=12 + T=6 + breathing)
const ARC_RESERVE = 24;     // corner clearance for matched concentric resize arc (G=12 + T=6 + breathing)
const LABEL_RESERVE = 34;   // top clearance for Main/Sub captions & scale pill in Developer View
const WELL = 3;             // page recess padding (px, each side)
const ROTATION = { "book-right": "90° CCW", "book-left": "90° CW", vertical: "0°" };

/* Synced 1:1 with src/decomp/include/game/scene_ids.h */
const SCENE_NAMES = {
  0x00: "SCENE_NONE",
  0x01: "SCENE_LOGO_NINTENDO",
  0x02: "SCENE_LOGO_COPYRIGHT",
  0x03: "SCENE_TITLE",
  0x04: "SCENE_QUICK_PLAY_INTRO",
  0x05: "SCENE_QUICK_STROOP_CONFIRM",
  0x06: "SCENE_KAWASHIMA_06",
  0x07: "SCENE_QUICK_CALC_CONFIRM",
  0x08: "SCENE_WIRELESS_MENU",
  0x09: "SCENE_WIRELESS_VS_HOST",
  0x0a: "SCENE_WIRELESS_VS_WAIT",
  0x0b: "SCENE_WIRELESS_VS_LOBBY",
  0x0c: "SCENE_WIRELESS_DEMO_HOST",
  0x0d: "SCENE_KAWASHIMA_0D",
  0x0e: "SCENE_BRAIN_AGE_RESULT",
  0x0f: "SCENE_BRAIN_AGE_RESULT_DEMO",
  0x10: "SCENE_CALC_100",
  0x11: "SCENE_CALC_20",
  0x12: "SCENE_CALC_100_HARD",
  0x13: "SCENE_VOICE_CALC",
  0x14: "SCENE_CALC_VARIANT_14",
  0x15: "SCENE_CALC_VARIANT_15",
  0x16: "SCENE_CALC_VARIANT_16",
  0x17: "SCENE_CALC_VARIANT_17",
  0x18: "SCENE_HOME_MENU",
  0x19: "SCENE_PROFILE_SELECT",
  0x1b: "SCENE_STROOP_50_ALT",
  0x1c: "SCENE_STROOP_20",
  0x1d: "SCENE_STROOP_50",
  0x1e: "SCENE_DEBUG_LAUNCHER_1E",
  0x1f: "SCENE_EMPTY",
  0x20: "SCENE_TRIANGLE_MATH_NORMAL",
  0x21: "SCENE_TRIANGLE_MATH_HARD",
  0x22: "SCENE_TRIANGLE_MATH_MODE2",
  0x23: "SCENE_TRIANGLE_MATH_MODE3",
  0x24: "SCENE_TRIANGLE_MATH_MODE4",
  0x25: "SCENE_TRIANGLE_MATH_MODE5",
  0x26: "SCENE_TOGGLE_HANDEDNESS",
  0x27: "SCENE_SPEED_COUNTING",
  0x28: "SCENE_CONNECT_MAZE_0",
  0x29: "SCENE_CONNECT_MAZE_1",
  0x2a: "SCENE_WORD_MEMORY",
  0x2b: "SCENE_RESULT",
  0x2c: "SCENE_SYLLABLE_COUNT",
  0x2d: "SCENE_LOW_TO_HIGH",
  0x2e: "SCENE_RESULT_GRAPH",
  0x2f: "SCENE_RECORD_GRAPH",
  0x30: "SCENE_STAMP_CHECK",
  0x31: "SCENE_NUMBER_CRUNCHER",
  0x32: "SCENE_GAME_SELECT",
  0x33: "SCENE_DRAWING_QUIZ_NEW",
  0x34: "SCENE_DRAWING_QUIZ_REVIEW",
  0x35: "SCENE_DRAWING_QUIZ_ALT",
  0x36: "SCENE_TIME_CONFIRM",
  0x37: "SCENE_TIME_CONFIRM_ALT",
  0x38: "SCENE_HAND_SELECT",
  0x39: "SCENE_HAND_SELECT_ALT",
  0x3a: "SCENE_SIGNATURE_ENTRY",
  0x3b: "SCENE_SIGNATURE_ENTRY_ALT",
  0x3c: "SCENE_BIRTHDAY_ENTRY_YEAR",
  0x3d: "SCENE_BIRTHDAY_ENTRY_YEAR_ALT",
  0x3e: "SCENE_BIRTHDAY_ENTRY_MONTH",
  0x3f: "SCENE_BIRTHDAY_ENTRY_DAY",
  0x40: "SCENE_PROFILE_CONFIRM",
  0x41: "SCENE_GAME_EXPLAIN",
  0x42: "SCENE_DIFFICULTY_SELECT",
  0x43: "SCENE_COUNTDOWN",
  0x44: "SCENE_TIME_LAPSE",
  0x45: "SCENE_INTERVIEW",
  0x46: "SCENE_STAMP_DESIGN",
  0x47: "SCENE_HEAD_COUNT_NORMAL",
  0x48: "SCENE_HEAD_COUNT_HARD",
  0x49: "SCENE_OPTION_MENU",
  0x4a: "SCENE_OPTION_SETUP",
  0x4b: "SCENE_OPTION_TIPS",
  0x4c: "SCENE_OPTION_HAND_SELECT",
  0x4d: "SCENE_OPTION_READ_SETTING",
  0x4e: "SCENE_OPTION_SIGNATURE",
  0x4f: "SCENE_TRAINING_FEEDBACK",
  0x50: "SCENE_UNLOCK_ANNOUNCE",
  0x51: "SCENE_KAWASHIMA_51",
  0x52: "SCENE_KAWASHIMA_52",
  0x53: "SCENE_KAWASHIMA_53",
  0x54: "SCENE_KAWASHIMA_54",
  0x55: "SCENE_KAWASHIMA_55",
  0x56: "SCENE_KAWASHIMA_56",
  0x57: "SCENE_NEW_PROFILE_INTRO",
  0x58: "SCENE_KAWASHIMA_58",
  0x59: "SCENE_OPTION_ERASE_DATA",
  0x5a: "SCENE_KAWASHIMA_5A",
  0x5b: "SCENE_FIRST_CHECK_MIC_PROMPT",
  0x5c: "SCENE_CHECK_MIC_PROMPT",
  0x5d: "SCENE_PROFILE_CREATED",
  0x5e: "SCENE_DUMMY",
  0x5f: "SCENE_DRAWING_GALLERY",
  0x60: "SCENE_DRAWING_GALLERY_ALT1",
  0x61: "SCENE_DRAWING_GALLERY_ALT2",
  0x62: "SCENE_DAILY_GREETING",
  0x63: "SCENE_KAWASHIMA_63",
  0x64: "SCENE_KAWASHIMA_64",
  0x65: "SCENE_CHECK_VOICE_PROMPT",
  0x66: "SCENE_CHECK_CONTINUE_PROMPT",
  0x67: "SCENE_DAILY_EVENT_HOST",
  0x68: "SCENE_KAWASHIMA_68",
  0x69: "SCENE_TRAINING_QUIET_PROMPT",
  0x6a: "SCENE_TRAINING_START_PROMPT",
  0x6c: "SCENE_SOFT_RESET",
  0x6d: "SCENE_DEBUG_FILL_SAVE",
  0x6e: "SCENE_READING_ALOUD",
  0x6f: "SCENE_READING_ALOUD_ALT",
  0x70: "SCENE_READING_CREDITS_0",
  0x71: "SCENE_READING_CREDITS_1",
  0x72: "SCENE_READING_CREDITS_2",
  0x73: "SCENE_READING_CREDITS_3",
  0x74: "SCENE_READING_PREVIEW",
  0x76: "SCENE_RANKING",
  0x77: "SCENE_QUICK_PLAY_MENU",
  0x78: "SCENE_KAWASHIMA_78",
  0x79: "SCENE_LOGO_CAUTION",
  0x7a: "SCENE_SUDOKU_PLAY",
  0x7b: "SCENE_SUDOKU_QUICK_PLAY",
  0x7c: "SCENE_SUDOKU_MENU",
  0x7d: "SCENE_SUDOKU_SELECT",
  0x7e: "SCENE_SUDOKU_INTRO",
  0x7f: "SCENE_SUDOKU_KAWASHIMA_7F",
  0x80: "SCENE_SUDOKU_ASSIST_PROMPT",
  0x81: "SCENE_SUDOKU_RESUME_PROMPT",
  0x82: "SCENE_SUDOKU_SUSPEND_RESUME_MENU",
  0x83: "SCENE_SUDOKU_SUSPEND_OVERWRITE",
  0x84: "SCENE_SUDOKU_OVERWRITE_CONFIRM",
  0x85: "SCENE_SUDOKU_GUIDE",
  0x86: "SCENE_SUDOKU_LESSON",
  0x87: "SCENE_SUDOKU_LESSON_ALT1",
  0x88: "SCENE_SUDOKU_LESSON_ALT2",
  0x89: "SCENE_SUDOKU_HARD_UNLOCKED",
  0x8a: "SCENE_SUDOKU_CONGRATS_A",
  0x8b: "SCENE_SUDOKU_CONGRATS_B",
  0x8c: "SCENE_SUDOKU_DOWNLOAD",
};

/* -------------------------------------------------------------------- state */
const saved = store.get();
const state = {
  view: "player",                                  // 'player' | 'dev'
  layout: ROTATION[saved.layout] ? saved.layout : "book-right", // 'book-right' | 'book-left' | 'vertical'
  theme: saved.theme === "dark" ? "dark" : "light",             // 'light' | 'dark' (Ceramic Frost)
  stylusMode: ["auto", "off", "pen-only"].includes(saved.stylusMode) ? saved.stylusMode : "auto",
  stylusPenDetected: false,
  rom: null,                                       // { name, size, verified } once mounted
  gate: "ready",                                   // 'ready' | 'dragover' | 'verifying' | 'mismatch' | 'success'
  gateOpen: false,                                 // force ROM gate open over a loaded game
  sound: saved.sound ?? true,
  volume: typeof saved.volume === "number" ? clamp(saved.volume, 0, 100) : 80,
  mic: "off",                                      // 'off' | 'requesting' | 'active' | 'denied'
  paused: false,
  trap: null,                                      // { message, frame, scene, stack[] }
  scale: typeof saved.scale === "number" ? saved.scale : null, // float mode user scale (null = 2.00x default)
  pos: saved.pos ?? null,                          // float mode book centre as stage fractions { fx, fy }
  devInspectorOpen: saved.devInspectorOpen ?? true,
  devSettingsOpen: saved.devSettingsOpen ?? true,
  sram: "Clean",                                   // 'Clean' | 'Dirty' | 'Saved'
  rememberRom: saved.rememberRom === true,         // opt-in local ROM caching
  storagePersisted: null,                          // null | true | false
  backups: [],                                     // cached metadata list [{ id, ts, reason, dayKey }]
  metrics: null,
  fitMax: 2.0,
};

const persist = () =>
  store.set({
    ...store.get(),
    layout: state.layout,
    theme: state.theme,
    stylusMode: state.stylusMode,
    sound: state.sound,
    volume: state.volume,
    scale: state.scale,
    pos: state.pos,
    devInspectorOpen: state.devInspectorOpen,
    devSettingsOpen: state.devSettingsOpen,
    rememberRom: state.rememberRom,
  });
const persistFlag = (k, v) => store.set({ ...store.get(), [k]: v });

/* ----------------------------------------------------------------- elements */
const el = {
  app: $("#app"),
  playerView: $("#player-view"),
  stage: $("#stage"),
  devView: $("#dev-view"),
  book: $("#book"),
  shell: $(".book-shell"),
  movePill: $("#book-move-pill"),
  moveHint: $("#move-pill-hint"),
  resizeArc: $("#book-resize-arc"),
  resizeHint: $("#resize-hint"),
  resizeReadout: $("#resize-readout"),
  pageTop: $("#page-top"),
  pageTouch: $("#page-touch"),
  labelTopEngine: $("#label-top-engine"),
  labelTouchEngine: $("#label-touch-engine"),
  canvasTop: $("#screen-top"),
  canvasTouch: $("#screen-touch"),
  devSlot: $("#dev-book-slot"),
  devScale: $("#dev-scale"),
  devSettingsPanel: $("#dev-settings-panel"),
  devSettingsSlot: $("#dev-settings-slot"),
  devInspectorPanel: $("#inspector"),
  devCollapseInspector: $("#dev-collapse-inspector"),
  devCollapseSettings: $("#dev-collapse-settings"),
  devReopenInspector: $("#dev-reopen-inspector"),
  devReopenSettings: $("#dev-reopen-settings"),
  gate: $("#rom-gate"),
  verifyingTitle: $("#rom-verifying-title"),
  gateFile: $("#rom-gate-file"),
  gateDetail: $("#rom-gate-detail"),
  romFound: $("#rom-found"),
  romFoundCode: $("#rom-found-code"),
  romExpected: $("#rom-expected"),
  romCancel: $("#rom-cancel"),
  romInput: $("#rom-input"),
  savInput: $("#sav-input"),
  settings: $("#settings"),
  settingsBody: $("#settings-body"),
  scrim: $("#settings-scrim"),
  feedbackDialog: $("#feedback-dialog"),
  feedbackScrim: $("#feedback-scrim"),
  feedbackForm: $("#feedback-form"),
  feedbackClose: $("#feedback-close"),
  fbMessage: $("#fb-message"),
  fbCount: $("#fb-count"),
  fbContact: $("#fb-contact"),
  fbWebsite: $("#fb-website"),
  fbIncludeInfo: $("#fb-include-info"),
  fbInfoPreview: $("#fb-info-preview"),
  fbStatus: $("#fb-status"),
  fbCopyReport: $("#fb-copy-report"),
  fbCancel: $("#fb-cancel"),
  fbSubmit: $("#fb-submit"),
  btnSound: $("#btn-sound"),
  btnFeedback: $("#btn-feedback"),
  btnHand: $("#btn-hand"),
  handWrap: $(".hand-btn-wrap"),
  btnSettings: $("#btn-settings"),
  setStylusNote: $("#set-stylus-note"),
  setStylusNoteText: $("#set-stylus-note-text"),
  setStylusReset: $("#set-stylus-reset"),
  setSound: $("#set-sound"),
  setQueueTab: $("#set-queue-tab"),
  setVolume: $("#set-volume"),
  setVolumeOut: $("#set-volume-out"),
  setMic: $("#set-mic"),
  setMicStatus: $("#set-mic-status"),
  setMicMeter: $("#set-mic-meter"),
  setPause: $("#set-pause"),
  setScale: $("#set-scale"),
  setScaleOut: $("#set-scale-out"),
  setRomName: $("#set-rom-name"),
  setSramStatus: $("#set-sram-status"),
  setBackupWrap: $("#set-backup-wrap"),
  setBackupSelect: $("#set-sav-backup-select"),
  setBackupRestore: $("#set-sav-restore"),
  romRememberCheck: $("#rom-remember-check"),
  romRememberNote: $("#rom-remember-note"),
  setRomRemember: $("#set-rom-remember"),
  setRomRememberNote: $("#set-rom-remember-note"),
  fullscreenBtnWrap: $("#fullscreen-btn-wrap"),
  btnFullscreen: $("#btn-fullscreen"),
  fullscreenHint: $("#fullscreen-hint"),
  fullscreenHintTip: $("#fullscreen-hint-tip"),
  fullscreenHintDismiss: $("#fullscreen-hint-dismiss"),
  setFullscreenRow: $("#set-fullscreen-row"),
  setFullscreenBtn: $("#set-fullscreen-btn"),
  setStorageBadge: $("#set-storage-badge"),
  setStorageNote: $("#set-storage-note"),
  setPwaSection: $("#set-pwa-section"),
  setPwaPromptRow: $("#set-pwa-prompt-row"),
  setPwaInstall: $("#set-pwa-install"),
  setPwaIosGuide: $("#set-pwa-ios-guide"),
  devPause: $("#dev-pause"),
  devStep: $("#dev-step"),
  devTrap: $("#dev-trap"),
  playerTrap: $("#player-trap"),
  fsLog: $("#insp-fs-log"),
  spark: $("#insp-fps-spark"),
  toastRegion: $("#toast-region"),
};
el.app.style.setProperty("--hold-ms", HOLD_MS + "ms");

const ctxTop = el.canvasTop.getContext("2d", { alpha: false });
const ctxTouch = el.canvasTouch.getContext("2d", { alpha: false });
let imgDataTop = ctxTop.createImageData(192, 256);
let imgDataTouch = ctxTouch.createImageData(192, 256);

const mqCompact = matchMedia(COMPACT_QUERY);
const mode = () => (mqCompact.matches ? "compact" : "float");
const isFloatInteractive = () => mode() === "float";
const activeStage = () => (state.view === "dev" ? el.devSlot : el.stage);
const gateVisible = () => !state.rom || state.gateOpen;

/* ----------------------------------------------------------- runtime state */
let expectedRomSha = EXPECTED_ROM_SHA256;
let wasmMod = null;
let romHeapPtr = 0;
let currentRomBytes = null;
let running = false;
let rafId = 0;
let activeLoopTick = null;
let tabHidden = document.visibilityState === "hidden";
let audioSuspendedForBg = false;
let gameFramesCount = 0;
let displayFramesCount = 0;
let fpsLastTime = performance.now();
let currentGameFps = 0;
let currentDisplayHz = 60;
let lastRafTime = 0;
let frameAccumMs = 0;
let audioSampleAccum = 0;
let workletBufferedFrames = 2400;
let lastRenderedFsCount = -1;
let lastInspectorPaint = 0;
let lastSparkSample = 0;
let fsLogClearedAtCount = 0;
const fpsSpark = [];

/* ---- Web Audio (AudioWorklet) & Opt-In Microphone State ---- */
let audioCtx = null;
let audioNode = null;
let audioInitPromise = null;
let audioOutPtr = 0;

let micStream = null;
let micSource = null;
let micNode = null;
let micHeapPtr = 0;
let micWorkletLoaded = false;

/* ---- High-Frequency Stylus & Touch Queue State ---- */
let activePointerId = null;
let activePointerType = null;
let touchDownNow = false;
let touchLastX = 0;
let touchLastY = 0;
const touchQueue = []; // entries: { down: 0|1, x, y }

/* ---- Instant SRAM Flush & Unload Guard State ---- */
let sramDebounceTimer = 0;
let sramFirstDirtyAt = 0;
let sramDirtyPending = false;
let sramFlushInFlight = 0;
let storagePersistRequested = false;

/* ---- Screen Wake Lock & PWA State ---- */
let wakeLockSentinel = null;
let deferredInstallPrompt = null;

/* ======================================================================
   IndexedDB Storage Helpers (preserves existing keys + rolling backups)
   ====================================================================== */
let dbPromise = null;
function openDb() {
  if (dbPromise) return dbPromise;
  dbPromise = new Promise((resolve, reject) => {
    const req = indexedDB.open(DB_NAME, 1);
    req.onupgradeneeded = () => {
      const db = req.result;
      if (!db.objectStoreNames.contains(DB_STORE)) {
        db.createObjectStore(DB_STORE);
      }
    };
    req.onsuccess = () => resolve(req.result);
    req.onerror = () => {
      dbPromise = null;
      reject(req.error);
    };
  });
  return dbPromise;
}

async function dbGet(key) {
  const db = await openDb();
  return new Promise((resolve, reject) => {
    const tx = db.transaction(DB_STORE, "readonly");
    const req = tx.objectStore(DB_STORE).get(key);
    req.onsuccess = () => resolve(req.result ?? null);
    req.onerror = () => reject(req.error);
  });
}

async function dbSet(key, val) {
  const db = await openDb();
  return new Promise((resolve, reject) => {
    const tx = db.transaction(DB_STORE, "readwrite");
    tx.objectStore(DB_STORE).put(val, key);
    tx.oncomplete = () => resolve();
    tx.onerror = () => reject(tx.error);
  });
}

async function dbDel(key) {
  const db = await openDb();
  return new Promise((resolve, reject) => {
    const tx = db.transaction(DB_STORE, "readwrite");
    tx.objectStore(DB_STORE).delete(key);
    tx.oncomplete = () => resolve();
    tx.onerror = () => reject(tx.error);
  });
}

function localDayKey(ts = Date.now()) {
  const d = new Date(ts);
  const y = d.getFullYear();
  const m = String(d.getMonth() + 1).padStart(2, "0");
  const day = String(d.getDate()).padStart(2, "0");
  return `${y}-${m}-${day}`;
}

function isSramBlank(bytes) {
  if (!bytes || bytes.length === 0) return true;
  for (let i = 0; i < bytes.length; i++) {
    if (bytes[i] !== 0xff && bytes[i] !== 0x00) return false;
  }
  return true;
}

function formatBackupLabel(item) {
  const d = new Date(item.ts);
  const dt = d.toLocaleString(undefined, {
    month: "short",
    day: "numeric",
    hour: "numeric",
    minute: "2-digit",
  });
  return `${dt} · ${item.reason}`;
}

async function loadBackupsMeta() {
  try {
    const list = (await dbGet(KEY_SAV_BACKUPS)) || [];
    state.backups = Array.isArray(list)
      ? list.map((b) => ({ id: b.id, ts: b.ts, reason: b.reason, dayKey: b.dayKey }))
      : [];
  } catch {
    state.backups = [];
  }
  renderBackupControls();
}

async function saveBackupSnapshot(bytes, reason, { dailyOnce = false } = {}) {
  if (!bytes || bytes.byteLength === 0 || isSramBlank(bytes)) return false;
  try {
    const existing = (await dbGet(KEY_SAV_BACKUPS)) || [];
    const list = Array.isArray(existing) ? existing.slice() : [];
    const dayKey = localDayKey();
    if (dailyOnce && list.some((b) => b.dayKey === dayKey && b.reason === "Daily backup")) {
      return false;
    }
    const snap = {
      id: `${Date.now()}-${Math.random().toString(36).slice(2, 7)}`,
      ts: Date.now(),
      reason,
      dayKey,
      data: new Uint8Array(bytes),
    };
    list.unshift(snap);
    while (list.length > MAX_SAV_BACKUPS) list.pop();
    await dbSet(KEY_SAV_BACKUPS, list);
    state.backups = list.map((b) => ({ id: b.id, ts: b.ts, reason: b.reason, dayKey: b.dayKey }));
    renderBackupControls();
    return true;
  } catch {
    return false;
  }
}

function renderBackupControls() {
  const has = state.backups.length > 0;
  el.setBackupWrap.hidden = !has;
  if (!has) return;
  const prevVal = el.setBackupSelect.value;
  el.setBackupSelect.textContent = "";
  for (const b of state.backups) {
    const opt = document.createElement("option");
    opt.value = b.id;
    opt.textContent = formatBackupLabel(b);
    el.setBackupSelect.appendChild(opt);
  }
  if (prevVal && state.backups.some((b) => b.id === prevVal)) {
    el.setBackupSelect.value = prevVal;
  }
  el.setBackupRestore.disabled = !state.rom;
}

/* ======================================================================
   Safari 7-Day Storage Eviction Protection (navigator.storage.persist)
   ====================================================================== */
function isStandalonePwa() {
  return (
    window.matchMedia("(display-mode: standalone)").matches ||
    window.navigator.standalone === true
  );
}

function detectBrowserProfile() {
  const ua = navigator.userAgent || "";
  const isIos =
    /iPad|iPhone|iPod/.test(ua) ||
    (navigator.platform === "MacIntel" && navigator.maxTouchPoints > 1);
  const isAndroid = /Android/i.test(ua);
  const isFirefox = /Firefox|FxiOS/i.test(ua);
  const isEdge = /EdgA|EdgiOS|Edg\//i.test(ua);
  const isChrome = /Chrome|CriOS/i.test(ua) && !isEdge;
  const isSafari = isIos && /WebKit/i.test(ua) && !/CriOS|FxiOS|EdgiOS|OPiOS/i.test(ua);
  return { isIos, isAndroid, isFirefox, isChrome, isEdge, isSafari };
}

function isIosSafari() {
  return detectBrowserProfile().isSafari;
}

function supportsFullscreen() {
  const docEl = document.documentElement;
  return Boolean(
    (document.fullscreenEnabled || document.webkitFullscreenEnabled) &&
    (typeof docEl?.requestFullscreen === "function" || typeof docEl?.webkitRequestFullscreen === "function")
  );
}

function isFullscreenActive() {
  return Boolean(document.fullscreenElement || document.webkitFullscreenElement);
}

async function toggleFullscreen() {
  try {
    if (isFullscreenActive()) {
      if (typeof document.exitFullscreen === "function") await document.exitFullscreen();
      else if (typeof document.webkitExitFullscreen === "function") await document.webkitExitFullscreen();
    } else {
      const docEl = document.documentElement;
      if (typeof docEl.requestFullscreen === "function") {
        await docEl.requestFullscreen({ navigationUI: "hide" });
      } else if (typeof docEl.webkitRequestFullscreen === "function") {
        await docEl.webkitRequestFullscreen();
      }
    }
  } catch (err) {
    console.warn("[brainage-web] Fullscreen toggle failed:", err);
  } finally {
    renderFullscreenUi();
    requestLayout();
  }
}

let fullscreenHoldCtrl = null;
let fullscreenAutoHintShown = false;
let fullscreenAutoHintTimer = 0;

function renderFullscreenUi() {
  const standalone = isStandalonePwa();
  const fsActive = isFullscreenActive();
  const canFs = supportsFullscreen();
  const bp = detectBrowserProfile();

  if (el.setFullscreenRow && el.setFullscreenBtn) {
    el.setFullscreenRow.hidden = standalone || !canFs;
    el.setFullscreenBtn.querySelector("span").textContent = fsActive ? "Exit full screen" : "Full screen";
    el.setFullscreenBtn.querySelector("use")?.setAttribute("href", fsActive ? "#i-fullscreen-exit" : "#i-fullscreen");
  }

  const canShowQuickbarFs = !standalone && canFs;
  if (el.fullscreenBtnWrap) {
    el.fullscreenBtnWrap.hidden = !canShowQuickbarFs;
  }
  if (el.btnFullscreen) {
    el.btnFullscreen.querySelector(".icon use")?.setAttribute("href", fsActive ? "#i-fullscreen-exit" : "#i-fullscreen");
    el.btnFullscreen.setAttribute(
      "aria-label",
      fsActive ? "Exit full screen. Hold to exit full screen." : "Full screen. Hold to enter full screen."
    );
    el.btnFullscreen.setAttribute("title", fsActive ? "Hold to exit full screen" : "Hold to enter full screen");
  }
  const fsHintEl = $("#fullscreen-btn-hint");
  if (fsHintEl) {
    fsHintEl.textContent = fsActive ? "Hold to exit full screen" : "Hold to enter full screen";
  }

  const activelyVisible =
    canShowQuickbarFs &&
    Boolean(state.rom) &&
    !state.gateOpen &&
    state.view === "player" &&
    mode() === "compact" &&
    matchMedia("(orientation: landscape)").matches;

  if (activelyVisible && !fsActive && !fullscreenAutoHintShown) {
    fullscreenAutoHintShown = true;
    clearTimeout(fullscreenAutoHintTimer);
    fullscreenAutoHintTimer = setTimeout(() => {
      if (fullscreenHoldCtrl && !isFullscreenActive() && !isStandalonePwa()) {
        fullscreenHoldCtrl.showHint(3200);
      }
    }, 240);
  } else if (!activelyVisible || fsActive) {
    clearTimeout(fullscreenAutoHintTimer);
    if (el.fullscreenBtnWrap) el.fullscreenBtnWrap.classList.remove("show-hint");
  }

  // Fallback text-only pill ONLY on browsers without Fullscreen API (iOS Safari / iOS WebKit)
  if (el.fullscreenHint && el.fullscreenHintTip) {
    if (standalone || fsActive || canFs || store.get().fullscreenHintDismissed) {
      el.fullscreenHint.hidden = true;
    } else if (bp.isSafari) {
      el.fullscreenHint.hidden = false;
      el.fullscreenHintTip.textContent = "Tap aA → Hide Toolbar, or Share → Add to Home Screen";
    } else if (bp.isIos) {
      el.fullscreenHint.hidden = false;
      el.fullscreenHintTip.textContent = "Share → Add to Home Screen for full screen";
    } else {
      el.fullscreenHint.hidden = true;
    }
  }
}

async function refreshStorageStatus() {
  if (isStandalonePwa()) {
    state.storagePersisted = true;
    renderStorageStatus();
    return;
  }
  if (navigator.storage && typeof navigator.storage.persisted === "function") {
    try {
      state.storagePersisted = await navigator.storage.persisted();
    } catch {
      state.storagePersisted = false;
    }
  } else {
    state.storagePersisted = false;
  }
  renderStorageStatus();
}

async function requestPersistentStorage() {
  if (state.storagePersisted === true) return true;
  storagePersistRequested = true;
  if (navigator.storage && typeof navigator.storage.persist === "function") {
    try {
      const granted = await navigator.storage.persist();
      state.storagePersisted = Boolean(granted) || isStandalonePwa();
    } catch {
      await renderRememberRomUi();
renderFullscreenUi();
refreshStorageStatus();
      return Boolean(state.storagePersisted);
    }
    renderStorageStatus();
    return Boolean(state.storagePersisted);
  }
  await refreshStorageStatus();
  return Boolean(state.storagePersisted);
}

function renderRememberRomUi() {
  const on = Boolean(state.rememberRom);
  if (el.romRememberCheck) el.romRememberCheck.checked = on;
  if (el.romRememberNote) el.romRememberNote.hidden = !on;
  if (el.setRomRemember) el.setRomRemember.checked = on;
  if (el.setRomRememberNote) el.setRomRememberNote.hidden = !on || state.storagePersisted === true;
}

async function setRememberRom(enabled) {
  state.rememberRom = Boolean(enabled);
  persist();
  renderRememberRomUi();
  if (state.rememberRom) {
    await requestPersistentStorage();
    renderRememberRomUi();
    if (currentRomBytes && state.rom) {
      try {
        await dbSet(KEY_ROM, currentRomBytes);
        await dbSet(KEY_ROM_META, {
          name: state.rom.name,
          size: state.rom.size,
          verified: state.rom.verified,
        });
        toast("ROM saved locally for future visits", "check");
      } catch (err) {
        console.warn("[brainage-web] Failed to cache ROM:", err);
      }
    }
  } else {
    try {
      await dbDel(KEY_ROM);
      await dbDel(KEY_ROM_META);
    } catch (err) {
      console.warn("[brainage-web] Failed to clear cached ROM:", err);
    }
  }
}

function renderStorageStatus() {
  if (state.storagePersisted === true) {
    el.setStorageBadge.dataset.state = "ok";
    el.setStorageBadge.lastChild.textContent = "Persistent storage enabled";
    el.setStorageNote.hidden = true;
  } else if (state.storagePersisted === false) {
    el.setStorageBadge.dataset.state = "warn";
    el.setStorageBadge.lastChild.textContent = "Best-effort storage";
    el.setStorageNote.hidden = false;
  } else {
    el.setStorageBadge.dataset.state = "neutral";
    el.setStorageBadge.lastChild.textContent = "Checking…";
    el.setStorageNote.hidden = true;
  }
  renderRememberRomUi();
}

/* ======================================================================
   PWA Install App UI & Service Worker Registration
   ====================================================================== */
function renderPwaInstallUi() {
  renderFullscreenUi();
  if (isStandalonePwa()) {
    el.setPwaSection.hidden = true;
    return;
  }
  const bp = detectBrowserProfile();
  const canFs = supportsFullscreen();
  let hasGuide = false;

  if (deferredInstallPrompt) {
    el.setPwaPromptRow.hidden = false;
    el.setPwaIosGuide.hidden = true;
    hasGuide = true;
  } else if (bp.isSafari) {
    el.setPwaPromptRow.hidden = true;
    el.setPwaIosGuide.textContent = "iOS Safari: tap aA → Hide Toolbar, or Share → Add to Home Screen for full-screen offline play.";
    el.setPwaIosGuide.hidden = false;
    hasGuide = true;
  } else if (bp.isAndroid && bp.isFirefox) {
    el.setPwaPromptRow.hidden = true;
    el.setPwaIosGuide.textContent = "Firefox Android: tap Full screen above, or tap ⋮ → Add app to Home screen to hide the browser bar permanently.";
    el.setPwaIosGuide.hidden = false;
    hasGuide = true;
  } else if (bp.isIos) {
    el.setPwaPromptRow.hidden = true;
    el.setPwaIosGuide.textContent = "Tap Share → Add to Home Screen for full-screen offline play.";
    el.setPwaIosGuide.hidden = false;
    hasGuide = true;
  } else {
    el.setPwaPromptRow.hidden = true;
    el.setPwaIosGuide.hidden = true;
  }

  el.setPwaSection.hidden = !(canFs || hasGuide);
}

window.addEventListener("beforeinstallprompt", (e) => {
  e.preventDefault();
  deferredInstallPrompt = e;
  renderPwaInstallUi();
});

window.addEventListener("appinstalled", () => {
  deferredInstallPrompt = null;
  renderPwaInstallUi();
  refreshStorageStatus();
  toast("Brain Age installed for offline play", "check");
});

el.setPwaInstall.addEventListener("click", async () => {
  if (!deferredInstallPrompt) return;
  try {
    deferredInstallPrompt.prompt();
    const choice = await deferredInstallPrompt.userChoice;
    if (choice && choice.outcome === "accepted") {
      deferredInstallPrompt = null;
    }
  } catch {
    /* ignore */
  }
  renderPwaInstallUi();
});

function resolveGitHubRepoUrl(loc = window.location) {
  try {
    const host = String((loc && loc.hostname) || "");
    if (/\.github\.io$/i.test(host)) {
      const owner = host.replace(/\.github\.io$/i, "");
      const segs = String((loc && loc.pathname) || "").split("/").filter(Boolean);
      if (owner && segs.length > 0) {
        return `https://github.com/${owner}/${segs[0]}`;
      }
      if (owner) {
        return `https://github.com/${owner}`;
      }
    }
  } catch {
    /* fallback to DEFAULT_GITHUB_URL */
  }
  return DEFAULT_GITHUB_URL;
}

function applyGitHubLinks() {
  const url = resolveGitHubRepoUrl(window.location);
  for (const link of $$("[data-github-link]")) {
    link.href = url;
  }
}

async function registerServiceWorker() {
  if (!("serviceWorker" in navigator)) return;
  if (!window.isSecureContext) return;
  try {
    await navigator.serviceWorker.register("./sw.js", { scope: "./" });
  } catch {
    /* static host without SW support */
  }
}

/* ======================================================================
   Screen Wake Lock API (active only during unpaused visible gameplay)
   ====================================================================== */
async function syncWakeLock() {
  if (!("wakeLock" in navigator) || !navigator.wakeLock) return;
  const shouldHold =
    Boolean(state.rom) &&
    running &&
    !state.paused &&
    !state.trap &&
    document.visibilityState === "visible";

  if (shouldHold) {
    if (wakeLockSentinel) return;
    try {
      const sentinel = await navigator.wakeLock.request("screen");
      wakeLockSentinel = sentinel;
      sentinel.addEventListener("release", () => {
        if (wakeLockSentinel === sentinel) wakeLockSentinel = null;
      });
    } catch {
      /* denied or battery saver — fail silently */
    }
  } else if (wakeLockSentinel) {
    const s = wakeLockSentinel;
    wakeLockSentinel = null;
    try {
      await s.release();
    } catch {
      /* ignore */
    }
  }
}

/* ======================================================================
   [KEEP] Book Geometry (Unified Closed Cover + Open Book + Compact Mode)
   ====================================================================== */
const pageSize = () => (state.layout === "vertical" ? [NDS_W, NDS_H] : [NDS_H, NDS_W]);
const snapPx = (v) => Math.round(v * devicePixelRatio) / devicePixelRatio;

function metrics(s, compact) {
  const [pw, ph] = pageSize();
  const vertical = state.layout === "vertical";
  const pad = Math.round(clamp(s * 5, 8, 16));
  const padY = compact ? 0 : pad;
  const gap = Math.round(clamp(s * 5, 8, 16));
  const cw = snapPx(pw * s);
  const ch = snapPx(ph * s);
  const ww = cw + WELL * 2;
  const wh = ch + WELL * 2;
  return {
    s,
    pad,
    padX: pad,
    padY,
    gap,
    well: WELL,
    cw,
    ch,
    w: (vertical ? ww : ww * 2 + gap) + pad * 2,
    h: (vertical ? wh * 2 + gap : wh) + padY * 2,
  };
}

function fitScale(aw, ah, compact) {
  const [pw, ph] = pageSize();
  const vertical = state.layout === "vertical";
  let s = Math.min(aw / (vertical ? pw : pw * 2), ah / (vertical ? ph * 2 : ph));
  for (let i = 0; i < 8; i++) {
    const m = metrics(s, compact);
    const k = Math.min(aw / m.w, ah / m.h);
    if (Math.abs(k - 1) < 0.002) break;
    s *= k;
  }
  while (s > 0.3) {
    const m = metrics(s, compact);
    if (m.w <= aw && m.h <= ah) break;
    s -= 0.01;
  }
  return Math.max(0.3, s);
}

function applyMetrics(m, availBox) {
  state.metrics = m;
  const root = el.app.style;
  root.setProperty("--book-pad-x", m.padX + "px");
  root.setProperty("--book-pad-y", m.padY + "px");
  root.setProperty("--book-spine-w", m.gap + "px");
  root.setProperty("--page-w", m.cw + "px");
  root.setProperty("--page-h", m.ch + "px");

  // Physically exact closed-book dimensions: exact height of open book & exact half-width.
  // On narrow portrait phones (< 500px wide where openW/2 < 260px), preserve the exact
  // closed-book portrait aspect ratio while scaling up cleanly for readable drop-zone text.
  const isVertical = state.layout === "vertical";
  const baseOpenW = isVertical ? (m.cw + WELL * 2) * 2 + m.gap + m.padX * 2 : m.w;
  const baseOpenH = isVertical ? m.ch + WELL * 2 + m.padY * 2 : m.h;
  let closedW = baseOpenW / 2;
  let closedH = baseOpenH;
  if (availBox && window.innerWidth < 500 && closedW < 260) {
    const ratio = closedW / closedH;
    const targetW = Math.min(availBox.w - 20, 344);
    let targetH = targetW / ratio;
    if (targetH > availBox.h - 16) {
      targetH = availBox.h - 16;
      closedW = targetH * ratio;
    } else {
      closedW = targetW;
    }
    closedH = targetH;
  }
  root.setProperty("--closed-w", snapPx(closedW) + "px");
  root.setProperty("--closed-h", snapPx(closedH) + "px");
}

const bookPos = { x: 0, y: 0 };
function setBookXY(x, y) {
  bookPos.x = x;
  bookPos.y = y;
  el.book.style.transform = `translate3d(${x}px, ${y}px, 0)`;
  if (state.view === "player" && state.metrics) {
    el.app.style.setProperty("--book-cx", x + state.metrics.w / 2 + "px");
    el.app.style.setProperty("--book-cy", y + state.metrics.h / 2 + "px");
  }
}

function stageReserves() {
  const arcOnLeft = state.layout !== "book-left";
  return {
    top: EDGE_MARGIN + (state.view === "dev" ? LABEL_RESERVE : 0),
    bottom: EDGE_MARGIN + PILL_RESERVE,
    left: EDGE_MARGIN + (arcOnLeft ? ARC_RESERVE : 0),
    right: EDGE_MARGIN + (arcOnLeft ? 0 : ARC_RESERVE),
  };
}

function bounds(m, vw, vh) {
  const r = stageReserves();
  return {
    minX: r.left + m.w / 2,
    maxX: vw - r.right - m.w / 2,
    minY: r.top + m.h / 2,
    maxY: vh - r.bottom - m.h / 2,
  };
}

function clampCenter(x, y, m, vw, vh) {
  const b = bounds(m, vw, vh);
  return {
    x: b.minX > b.maxX ? (b.minX + b.maxX) / 2 : clamp(x, b.minX, b.maxX),
    y: b.minY > b.maxY ? (b.minY + b.maxY) / 2 : clamp(y, b.minY, b.maxY),
  };
}

function contentBox(node) {
  const cs = getComputedStyle(node);
  return {
    w: node.clientWidth - parseFloat(cs.paddingLeft) - parseFloat(cs.paddingRight),
    h: node.clientHeight - parseFloat(cs.paddingTop) - parseFloat(cs.paddingBottom),
  };
}

function layout() {
  const cur = mode();
  el.app.dataset.mode = cur;
  const isCompact = cur === "compact";
  el.movePill.inert = isCompact;
  el.resizeArc.setAttribute("tabindex", isCompact ? "-1" : "0");
  if (isCompact) layoutCompact();
  else layoutFloat();
}

const isCompactLandscape = () => mode() === "compact" && matchMedia("(orientation: landscape)").matches;

function layoutCompact() {
  el.book.style.transform = "";
  const trimY = isCompactLandscape();
  const box = contentBox(activeStage());
  const s = fitScale(Math.max(box.w - 2, 120), Math.max(box.h - 2, 90), trimY);
  applyMetrics(metrics(s, trimY), box);
  syncScaleReadouts();
  renderFullscreenUi();
}

function layoutFloat() {
  const host = activeStage();
  const vw = host.clientWidth;
  const vh = host.clientHeight;
  if (vw < 10 || vh < 10) return;
  const r = stageReserves();
  const fitMax = fitScale(Math.max(vw - r.left - r.right, 120), Math.max(vh - r.top - r.bottom, 90), false);
  state.fitMax = fitMax;
  const desired = state.scale == null ? DEFAULT_SCALE : state.scale;
  const minS = Math.min(1, fitMax);
  const s = clamp(desired, minS, fitMax);
  const m = metrics(s, false);
  applyMetrics(m, { w: vw, h: vh });
  const p = state.pos || { fx: 0.5, fy: 0.5 };
  const c = clampCenter(p.fx * vw, p.fy * vh, m, vw, vh);
  setBookXY(c.x - m.w / 2, c.y - m.h / 2);
  if (state.view === "player") {
    el.app.style.setProperty("--book-cx", c.x + "px");
    el.app.style.setProperty("--book-cy", c.y + "px");
  }
  syncScaleReadouts();
}

let layoutQueued = 0;
const requestLayout = () => {
  if (layoutQueued) return;
  layoutQueued = requestAnimationFrame(() => {
    layoutQueued = 0;
    layout();
  });
};
new ResizeObserver(requestLayout).observe(el.stage);
new ResizeObserver(requestLayout).observe(el.devSlot);
mqCompact.addEventListener("change", () => {
  cancelHold(false);
  cancelResize(false);
  layout();
  render();
});

function savePosFromBook() {
  const m = state.metrics;
  const host = activeStage();
  const vw = host.clientWidth;
  const vh = host.clientHeight;
  if (!m || !vw || !vh) return;
  state.pos = { fx: (bookPos.x + m.w / 2) / vw, fy: (bookPos.y + m.h / 2) / vh };
  persist();
}

function animateBook() {
  if (reducedMotion()) return;
  el.book.classList.add("is-animating");
  clearTimeout(animateBook.t);
  animateBook.t = setTimeout(() => el.book.classList.remove("is-animating"), 440);
}

function recenter() {
  state.pos = null;
  persist();
  if (isFloatInteractive()) {
    animateBook();
    layoutFloat();
  }
  toast("Screens recentered", "recenter");
}

/* ======================================================================
   [KEEP] Vision Pro Bottom Move Pill — Hold-to-drag state machine
   ====================================================================== */
const drag = {
  phase: "idle",
  id: null,
  timer: 0,
  sx: 0,
  sy: 0,
  ox: 0,
  oy: 0,
  x: 0,
  y: 0,
  raf: 0,
  lastTap: 0,
};

function onPillDown(e) {
  if (!isFloatInteractive() || drag.phase !== "idle" || resize.phase !== "idle") return;
  if (e.pointerType === "mouse" && e.button !== 0) return;
  e.preventDefault();
  el.movePill.setPointerCapture(e.pointerId);
  Object.assign(drag, {
    phase: "pressing",
    id: e.pointerId,
    sx: e.clientX,
    sy: e.clientY,
    ox: bookPos.x,
    oy: bookPos.y,
    x: bookPos.x,
    y: bookPos.y,
  });
  el.book.classList.remove("show-hint", "is-settling", "is-animating");
  el.book.classList.add("is-pressing");
  drag.timer = setTimeout(beginDrag, HOLD_MS);
}

function beginDrag() {
  if (drag.phase !== "pressing") return;
  drag.phase = "dragging";
  el.book.classList.remove("is-pressing");
  el.book.classList.add("is-lifted");
  if (navigator.vibrate) {
    try {
      navigator.vibrate(8);
    } catch {
      /* ignore */
    }
  }
  persistFlag("hintSeen", true);
}

function onPillMove(e) {
  if (e.pointerId !== drag.id) return;
  const dx = e.clientX - drag.sx;
  const dy = e.clientY - drag.sy;
  if (drag.phase === "pressing") {
    const slop = e.pointerType === "touch" ? 16 : SLOP_PX;
    if (Math.hypot(dx, dy) > slop) cancelHold(true);
    return;
  }
  if (drag.phase !== "dragging") return;
  const m = state.metrics;
  const host = activeStage();
  const vw = host.clientWidth;
  const vh = host.clientHeight;
  const c = clampCenter(drag.ox + dx + m.w / 2, drag.oy + dy + m.h / 2, m, vw, vh);
  drag.x = c.x - m.w / 2;
  drag.y = c.y - m.h / 2;
  if (!drag.raf) {
    drag.raf = requestAnimationFrame(() => {
      drag.raf = 0;
      setBookXY(drag.x, drag.y);
    });
  }
}

function onPillUp(e) {
  if (e.pointerId !== drag.id) return;
  if (drag.phase === "pressing") {
    cancelHold(false);
    const now = performance.now();
    if (now - drag.lastTap < DOUBLE_TAP_MS) {
      drag.lastTap = 0;
      recenter();
    } else {
      drag.lastTap = now;
    }
  } else if (drag.phase === "dragging") {
    commitDrag();
  }
}

function onPillCancel(e) {
  if (e.pointerId !== drag.id) return;
  if (drag.phase === "dragging") commitDrag();
  else cancelHold(false);
}

function endDragPhase() {
  clearTimeout(drag.timer);
  if (drag.id != null) {
    try {
      el.movePill.releasePointerCapture(drag.id);
    } catch {
      /* already released */
    }
  }
  drag.phase = "idle";
  drag.id = null;
  el.book.classList.remove("is-pressing", "is-lifted");
}

function commitDrag() {
  cancelAnimationFrame(drag.raf);
  drag.raf = 0;
  setBookXY(drag.x, drag.y);
  endDragPhase();
  savePosFromBook();
  el.book.classList.add("is-settling");
  setTimeout(() => el.book.classList.remove("is-settling"), 280);
}

function revertDrag() {
  cancelAnimationFrame(drag.raf);
  drag.raf = 0;
  endDragPhase();
  animateBook();
  setBookXY(drag.ox, drag.oy);
}

function cancelHold(nudge) {
  if (drag.phase === "idle") return;
  endDragPhase();
  if (nudge) {
    el.book.classList.add("is-nope");
    setTimeout(() => el.book.classList.remove("is-nope"), 300);
    flashHint("Hold a moment, then drag");
  }
}

function flashHint(text, ms = 1800) {
  const base = "Hold to move · Double-click to recenter";
  el.moveHint.textContent = text || base;
  el.book.classList.add("show-hint");
  clearTimeout(flashHint.t);
  flashHint.t = setTimeout(() => {
    el.book.classList.remove("show-hint");
    setTimeout(() => (el.moveHint.textContent = base), 250);
  }, ms);
}

el.movePill.addEventListener("pointerdown", onPillDown);
el.movePill.addEventListener("pointermove", onPillMove);
el.movePill.addEventListener("pointerup", onPillUp);
el.movePill.addEventListener("pointercancel", onPillCancel);
el.movePill.addEventListener("lostpointercapture", (e) => {
  if (drag.phase !== "idle") onPillCancel(e);
});
el.movePill.addEventListener("touchstart", (e) => e.preventDefault(), { passive: false });
el.movePill.addEventListener("selectstart", (e) => e.preventDefault());
el.movePill.addEventListener("contextmenu", (e) => e.preventDefault());
el.movePill.addEventListener("keydown", (e) => {
  if (!isFloatInteractive()) return;
  const step = e.shiftKey ? 40 : 10;
  const d = {
    ArrowLeft: [-step, 0],
    ArrowRight: [step, 0],
    ArrowUp: [0, -step],
    ArrowDown: [0, step],
  }[e.key];
  if (d) {
    e.preventDefault();
    const m = state.metrics;
    const host = activeStage();
    const c = clampCenter(
      bookPos.x + d[0] + m.w / 2,
      bookPos.y + d[1] + m.h / 2,
      m,
      host.clientWidth,
      host.clientHeight
    );
    setBookXY(c.x - m.w / 2, c.y - m.h / 2);
    savePosFromBook();
  } else if (e.key === "Home") {
    e.preventDefault();
    recenter();
  }
});

/* ======================================================================
   [KEEP] Handedness-Aware Concentric Corner Resize Arc (330ms hold-to-resize)
   ====================================================================== */
const resize = {
  phase: "idle",
  id: null,
  timer: 0,
  sx: 0,
  sy: 0,
  s0: 2,
  d0: 1,
  ux: -1,
  uy: 1,
  lastTap: 0,
};

function flashResizeHint(text, ms = 1800) {
  const base = "Hold to resize · Double-click to reset";
  el.resizeHint.textContent = text || base;
  el.book.classList.add("show-resize-hint");
  clearTimeout(flashResizeHint.t);
  flashResizeHint.t = setTimeout(() => {
    el.book.classList.remove("show-resize-hint");
    setTimeout(() => (el.resizeHint.textContent = base), 250);
  }, ms);
}

function onResizeDown(e) {
  if (!isFloatInteractive() || drag.phase !== "idle" || resize.phase !== "idle") return;
  if (e.pointerType === "mouse" && e.button !== 0) return;
  e.preventDefault();
  el.resizeArc.setPointerCapture(e.pointerId);
  const m = state.metrics;
  const d0 = Math.hypot(m.w, m.h) || 1;
  const arcOnLeft = state.layout !== "book-left";
  Object.assign(resize, {
    phase: "pressing",
    id: e.pointerId,
    sx: e.clientX,
    sy: e.clientY,
    s0: m.s,
    d0,
    ux: (arcOnLeft ? -m.w : m.w) / d0,
    uy: m.h / d0,
  });
  el.book.classList.remove("is-animating", "show-hint", "show-resize-hint");
  el.book.classList.add("is-resize-pressing");
  resize.timer = setTimeout(beginResize, HOLD_MS);
}

function beginResize() {
  if (resize.phase !== "pressing") return;
  resize.phase = "resizing";
  el.book.classList.remove("is-resize-pressing");
  el.book.classList.add("is-resizing");
  if (navigator.vibrate) {
    try {
      navigator.vibrate(8);
    } catch {
      /* ignore */
    }
  }
}

function onResizeMove(e) {
  if (e.pointerId !== resize.id) return;
  const dx = e.clientX - resize.sx;
  const dy = e.clientY - resize.sy;
  if (resize.phase === "pressing") {
    const slop = e.pointerType === "touch" ? 16 : SLOP_PX;
    if (Math.hypot(dx, dy) > slop) {
      cancelResize(false);
      flashResizeHint("Hold to resize");
    }
    return;
  }
  if (resize.phase !== "resizing") return;
  const dd = dx * resize.ux + dy * resize.uy;
  const minS = Math.min(1, state.fitMax);
  const nextS = clamp(resize.s0 * ((resize.d0 + 2 * dd) / resize.d0), minS, state.fitMax);
  state.scale = Math.round(nextS * 100) / 100;
  layoutFloat();
}

function cancelResize(revert) {
  if (resize.phase === "idle") return;
  clearTimeout(resize.timer);
  if (resize.id != null) {
    try {
      el.resizeArc.releasePointerCapture(resize.id);
    } catch {
      /* ignore */
    }
  }
  const s0 = resize.s0;
  const wasResizing = resize.phase === "resizing";
  resize.phase = "idle";
  resize.id = null;
  el.book.classList.remove("is-resize-pressing", "is-resizing");
  if (revert && wasResizing) {
    state.scale = s0;
    animateBook();
    layoutFloat();
  }
}

function onResizeUp(e) {
  if (e.pointerId !== resize.id) return;
  if (resize.phase === "pressing") {
    cancelResize(false);
    const now = performance.now();
    if (now - resize.lastTap < DOUBLE_TAP_MS) {
      resize.lastTap = 0;
      state.scale = null;
      animateBook();
      layoutFloat();
      persist();
      toast("Screen size reset to 2×", "recenter");
    } else {
      resize.lastTap = now;
      flashResizeHint("Hold to resize");
    }
    return;
  }
  if (resize.phase === "resizing") {
    cancelResize(false);
    persist();
  }
}

el.resizeArc.addEventListener("pointerdown", onResizeDown);
el.resizeArc.addEventListener("pointermove", onResizeMove);
el.resizeArc.addEventListener("pointerup", onResizeUp);
el.resizeArc.addEventListener("pointercancel", () => cancelResize(false));
el.resizeArc.addEventListener("lostpointercapture", () => {
  if (resize.phase !== "idle") cancelResize(false);
});
el.resizeArc.addEventListener("touchstart", (e) => e.preventDefault(), { passive: false });
el.resizeArc.addEventListener("selectstart", (e) => e.preventDefault());
el.resizeArc.addEventListener("contextmenu", (e) => e.preventDefault());
el.resizeArc.addEventListener("keydown", (e) => {
  if (!isFloatInteractive()) return;
  const minS = Math.min(1, state.fitMax);
  if (["ArrowRight", "ArrowDown", "+", "="].includes(e.key)) {
    e.preventDefault();
    state.scale =
      Math.round(clamp((state.metrics ? state.metrics.s : DEFAULT_SCALE) + 0.05, minS, state.fitMax) * 100) / 100;
    layoutFloat();
    persist();
  } else if (["ArrowLeft", "ArrowUp", "-"].includes(e.key)) {
    e.preventDefault();
    state.scale =
      Math.round(clamp((state.metrics ? state.metrics.s : DEFAULT_SCALE) - 0.05, minS, state.fitMax) * 100) / 100;
    layoutFloat();
    persist();
  } else if (e.key === "Home") {
    e.preventDefault();
    state.scale = null;
    animateBook();
    layoutFloat();
    persist();
  }
});

/* ======================================================================
   Quick Toolbar: Shared Press-and-Hold Controller (ALL quickbar controls)
   ====================================================================== */
const activeQuickbarCancels = new Set();
function cancelAllQuickbarHolds() {
  for (const cancel of activeQuickbarCancels) cancel();
}
function hideAllQuickbarHints() {
  $$(".qb-hold-wrap.show-hint, .hand-btn-wrap.show-hint").forEach((w) =>
    w.classList.remove("show-hint")
  );
}

function attachQuickbarHold(button, onActivate, options = {}) {
  if (!button || typeof onActivate !== "function") return null;
  const wrap = button.closest(".qb-hold-wrap") || button.parentElement;
  const duration = typeof options.holdMs === "number" ? options.holdMs : HOLD_MS;
  const flashClass = options.flashClass || "is-activated";
  const hold = {
    active: false,
    id: null,
    timer: 0,
    hintTimer: 0,
    sx: 0,
    sy: 0,
    triggered: false,
    keyDown: false,
  };

  function isWithinHoldZone(e) {
    const isTouch = e.pointerType === "touch";
    const pad = isTouch ? 28 : 16;
    const radius = isTouch ? 24 : 12;
    const rect = button.getBoundingClientRect();
    const inRect =
      e.clientX >= rect.left - pad &&
      e.clientX <= rect.right + pad &&
      e.clientY >= rect.top - pad &&
      e.clientY <= rect.bottom + pad;
    if (inRect) return true;
    return Math.hypot(e.clientX - hold.sx, e.clientY - hold.sy) <= radius;
  }

  function showHint(ms = 1600) {
    if (!wrap) return;
    hideAllQuickbarHints();
    wrap.classList.add("show-hint");
    clearTimeout(hold.hintTimer);
    hold.hintTimer = setTimeout(() => wrap.classList.remove("show-hint"), ms);
  }

  function endHold() {
    clearTimeout(hold.timer);
    hold.timer = 0;
    if (hold.id != null) {
      try {
        button.releasePointerCapture(hold.id);
      } catch {
        /* ignore */
      }
    }
    hold.active = false;
    hold.id = null;
    hold.keyDown = false;
    button.classList.remove("is-holding");
    activeQuickbarCancels.delete(endHold);
  }

  function fire() {
    if (!hold.active) return;
    hold.triggered = true;
    endHold();
    button.classList.add(flashClass);
    setTimeout(() => button.classList.remove(flashClass), 380);
    if (navigator.vibrate) {
      try {
        navigator.vibrate(8);
      } catch {
        /* ignore */
      }
    }
    onActivate();
  }

  button.addEventListener("touchstart", (e) => {
    // Prevent native Android Firefox / iOS Safari long-press text selection & callout menus
    e.preventDefault();
  }, { passive: false });

  button.addEventListener("pointerdown", (e) => {
    if (e.pointerType === "mouse" && e.button !== 0) return;
    if (hold.active) return;
    e.preventDefault();
    try {
      window.getSelection?.()?.removeAllRanges?.();
    } catch {
      /* ignore */
    }
    try {
      button.setPointerCapture(e.pointerId);
    } catch {
      /* synthetic / unsupported pointer capture */
    }
    Object.assign(hold, {
      active: true,
      id: e.pointerId,
      sx: e.clientX,
      sy: e.clientY,
      triggered: false,
      keyDown: false,
    });
    activeQuickbarCancels.add(endHold);
    if (typeof options.onPressStart === "function") options.onPressStart();
    hideAllQuickbarHints();
    button.classList.add("is-holding");
    hold.timer = setTimeout(fire, duration);
  });

  button.addEventListener("pointermove", (e) => {
    if (!hold.active || e.pointerId !== hold.id) return;
    if (!isWithinHoldZone(e)) {
      endHold();
    }
  });

  button.addEventListener("pointerleave", (e) => {
    if (!hold.active || e.pointerId !== hold.id) return;
    if (typeof button.hasPointerCapture === "function" && button.hasPointerCapture(e.pointerId)) {
      return;
    }
    endHold();
  });

  button.addEventListener("pointerup", (e) => {
    if (!hold.active && !hold.triggered) return;
    if (hold.id != null && e.pointerId !== hold.id) return;
    const wasTriggered = hold.triggered;
    hold.triggered = false;
    endHold();
    if (!wasTriggered) showHint();
  });

  button.addEventListener("pointercancel", () => {
    hold.triggered = false;
    endHold();
  });

  button.addEventListener("lostpointercapture", () => {
    if (hold.active) {
      hold.triggered = false;
      endHold();
    }
  });

  // Suppress native click events so accidental quick taps never trigger quickbar controls
  button.addEventListener("click", (e) => {
    e.preventDefault();
    e.stopImmediatePropagation();
  });

  button.addEventListener("selectstart", (e) => e.preventDefault());
  button.addEventListener("contextmenu", (e) => e.preventDefault());

  button.addEventListener("keydown", (e) => {
    if ((e.key !== " " && e.key !== "Enter") || e.repeat) return;
    e.preventDefault();
    if (hold.active) return;
    Object.assign(hold, { active: true, id: null, keyDown: true, triggered: false });
    activeQuickbarCancels.add(endHold);
    if (typeof options.onPressStart === "function") options.onPressStart();
    hideAllQuickbarHints();
    button.classList.add("is-holding");
    hold.timer = setTimeout(fire, duration);
  });

  button.addEventListener("keyup", (e) => {
    if (e.key !== " " && e.key !== "Enter") return;
    if (!hold.keyDown && !hold.triggered) return;
    const wasTriggered = hold.triggered;
    hold.triggered = false;
    endHold();
    if (!wasTriggered) showHint();
  });

  button.addEventListener("blur", () => {
    if (hold.active) {
      hold.triggered = false;
      endHold();
    }
  });

  return { cancel: endHold, showHint };
}

function flipHandedness() {
  const next = state.layout === "book-left" ? "book-right" : "book-left";
  setLayout(next);
  toast(next === "book-left" ? "Left-handed · Writing on left" : "Right-handed · Writing on right", "check");
}

const playerChromeEl = $("#player-chrome");
if (playerChromeEl) {
  playerChromeEl.addEventListener("contextmenu", (e) => e.preventDefault());
  playerChromeEl.addEventListener("selectstart", (e) => e.preventDefault());
}

attachQuickbarHold(el.btnHand, flipHandedness, { flashClass: "is-flipped" });
attachQuickbarHold(el.btnSound, () => setSound(!state.sound), { onPressStart: () => ensureAudioStarted() });
attachQuickbarHold(el.btnFeedback, () => openFeedback());
attachQuickbarHold(el.btnSettings, () => openSettings());
fullscreenHoldCtrl = attachQuickbarHold(el.btnFullscreen, () => toggleFullscreen());

/* ======================================================================
   Web Audio (AudioWorklet PLL Sync) & Opt-In Microphone (11,025 Hz)
   ====================================================================== */
async function ensureAudioStarted() {
  if (tabHidden || document.visibilityState === "hidden") return false;
  if (audioCtx && audioNode) {
    if (audioCtx.state === "suspended") {
      try {
        audioCtx.resume().catch(() => {});
      } catch {
        /* awaiting user gesture */
      }
    }
    return true;
  }
  if (audioInitPromise) {
    if (audioCtx && audioCtx.state === "suspended") {
      try {
        audioCtx.resume().catch(() => {});
      } catch {
        /* ignore */
      }
    }
    return audioInitPromise;
  }
  audioInitPromise = (async () => {
    try {
      const AudioCtx = window.AudioContext || window.webkitAudioContext;
      if (!AudioCtx) return false;
      audioCtx = new AudioCtx();
      if (audioCtx.state === "suspended") {
        // Fire non-blockingly so worklet setup never stalls when called outside a strict gesture
        audioCtx.resume().catch(() => {});
      }
      await audioCtx.audioWorklet.addModule(new URL("./audio-worklet.js", import.meta.url).href);
      audioNode = new AudioWorkletNode(audioCtx, "brainage-audio-processor", {
        numberOfInputs: 0,
        numberOfOutputs: 1,
        outputChannelCount: [2],
      });
      audioNode.connect(audioCtx.destination);
      audioNode.port.onmessage = (ev) => {
        if (ev.data && ev.data.type === "status") {
          workletBufferedFrames = ev.data.buffered | 0;
        }
      };
      audioNode.port.postMessage({ type: "volume", value: state.volume / 100 });
      audioNode.port.postMessage({ type: "mute", muted: !state.sound });

      audioSampleAccum = 0;
      workletBufferedFrames = 0;
      if (wasmMod) {
        wasmMod._web_audio_init(audioCtx.sampleRate);
        if (!audioOutPtr) {
          audioOutPtr = wasmMod._web_alloc(AUDIO_MAX_CHUNK_FRAMES * 2 * 4);
        }
      }
      return true;
    } catch {
      audioInitPromise = null;
      return false;
    }
  })();
  return audioInitPromise;
}

// Unlock Web Audio on the very first user gesture anywhere on the page (ROM picker,
// fullscreen toggle, left/right screen tap, or keypress) so BGM plays immediately.
function unlockAudioFromGesture() {
  ensureAudioStarted();
}
for (const evName of ["pointerdown", "touchstart", "click", "keydown"]) {
  document.addEventListener(evName, unlockAudioFromGesture, { capture: true, passive: true });
}

function resetAudioRing() {
  audioSampleAccum = 0;
  workletBufferedFrames = 0;
  if (audioNode) {
    audioNode.port.postMessage({ type: "reset" });
  }
}

function pumpAudioFrame() {
  if (tabHidden || document.visibilityState === "hidden") return;
  if (!wasmMod || !audioCtx || !audioNode || audioCtx.state !== "running") return;
  if (!audioOutPtr) {
    wasmMod._web_audio_init(audioCtx.sampleRate);
    audioOutPtr = wasmMod._web_alloc(AUDIO_MAX_CHUNK_FRAMES * 2 * 4);
  }
  if (!audioOutPtr) return;

  // Exact fractional sample count per DS frame (e.g. 802.3254 @ 48 kHz / 59.8261 Hz)
  // plus gentle +/-2 sample PLL lock to keep the worklet jitter buffer in [1800..4200] frames.
  let exactFrames = audioCtx.sampleRate / DS_HZ;
  if (workletBufferedFrames < 1800) {
    exactFrames += 2.0;
  } else if (workletBufferedFrames > 4200) {
    exactFrames -= 2.0;
  }
  audioSampleAccum += exactFrames;
  let numFrames = Math.floor(audioSampleAccum);
  audioSampleAccum -= numFrames;

  // Pre-fill ~2 frames of jitter headroom right after audio start/reset
  if (workletBufferedFrames === 0 && numFrames < 1600) {
    numFrames = Math.min(AUDIO_MAX_CHUNK_FRAMES, numFrames * 2);
    workletBufferedFrames = numFrames;
  }
  if (numFrames <= 0) return;
  if (numFrames > AUDIO_MAX_CHUNK_FRAMES) numFrames = AUDIO_MAX_CHUNK_FRAMES;

  wasmMod._web_audio_render(audioOutPtr, numFrames);
  const floatView = new Float32Array(wasmMod.HEAPU8.buffer, audioOutPtr, numFrames * 2);
  const copy = new Float32Array(floatView);
  audioNode.port.postMessage({ type: "samples", data: copy }, [copy.buffer]);
}

function setMicMeterLevel(level) {
  const clamped = clamp(level, 0, 1);
  el.setMicMeter.style.setProperty("--level", clamped.toFixed(3));
  el.setMicMeter.setAttribute("aria-valuenow", String(Math.round(clamped * 100)));
}

async function disableMic(nextState = "off") {
  state.mic = nextState;
  if (wasmMod) {
    wasmMod._web_set_mic_enabled(0);
  }
  if (micNode) {
    try {
      micNode.disconnect();
    } catch {
      /* ignore */
    }
    micNode = null;
  }
  if (micSource) {
    try {
      micSource.disconnect();
    } catch {
      /* ignore */
    }
    micSource = null;
  }
  if (micStream) {
    for (const t of micStream.getTracks()) t.stop();
    micStream = null;
  }
  setMicMeterLevel(0);
  render();
}

async function enableMic() {
  if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
    await disableMic("denied");
    toast(
      window.isSecureContext
        ? "Microphone unavailable in this browser"
        : "Microphone requires localhost or HTTPS",
      "mic-off"
    );
    return;
  }
  state.mic = "requesting";
  render();
  try {
    await ensureAudioStarted();
    if (!audioCtx) {
      await disableMic("denied");
      toast("Audio engine unavailable", "mic-off");
      return;
    }
    micStream = await navigator.mediaDevices.getUserMedia({
      audio: {
        echoCancellation: false,
        noiseSuppression: false,
        autoGainControl: false,
      },
    });
    if (!micWorkletLoaded) {
      await audioCtx.audioWorklet.addModule(new URL("./mic-worklet.js", import.meta.url).href);
      micWorkletLoaded = true;
    }
    micSource = audioCtx.createMediaStreamSource(micStream);
    micNode = new AudioWorkletNode(audioCtx, "brainage-mic-processor", {
      numberOfInputs: 1,
      numberOfOutputs: 0,
      channelCount: 1,
    });
    const targetRate = wasmMod ? wasmMod._web_get_mic_sample_rate() || 11025 : 11025;
    micNode.port.postMessage({ type: "rate", value: targetRate });
    micNode.port.onmessage = (ev) => {
      const msg = ev.data;
      if (!msg || msg.type !== "pcm" || state.mic !== "active") return;
      setMicMeterLevel((msg.level || 0) * 1.4);
      if (wasmMod && msg.samples && msg.samples.length > 0) {
        if (!micHeapPtr) {
          micHeapPtr = wasmMod._web_alloc(MIC_HEAP_SAMPLES * 2);
        }
        if (micHeapPtr) {
          const n = Math.min(msg.samples.length, MIC_HEAP_SAMPLES);
          new Int16Array(wasmMod.HEAPU8.buffer, micHeapPtr, n).set(msg.samples.subarray(0, n));
          wasmMod._web_push_mic_samples(micHeapPtr, n);
        }
      }
    };
    micSource.connect(micNode);
    state.mic = "active";
    if (wasmMod) {
      wasmMod._web_set_mic_enabled(1);
    }
    render();
  } catch (err) {
    const denied = err && (err.name === "NotAllowedError" || err.name === "PermissionDeniedError");
    await disableMic("denied");
    toast(
      denied
        ? "Microphone permission needed · allow it in site settings"
        : `Microphone error: ${err?.message || "unavailable"}`,
      "mic-off"
    );
  }
}

/* ======================================================================
   Screen Blitting (0° / 90° CCW / 90° CW + POWCNT1 Display-Swap Routing)
   ====================================================================== */
function resizeCanvases() {
  const [w, h] = pageSize();
  el.canvasTop.width = w;
  el.canvasTop.height = h;
  el.canvasTouch.width = w;
  el.canvasTouch.height = h;
  imgDataTop = ctxTop.createImageData(w, h);
  imgDataTouch = ctxTouch.createImageData(w, h);
}

function clearCanvases() {
  ctxTop.fillStyle = "#FFFFFF";
  ctxTop.fillRect(0, 0, el.canvasTop.width, el.canvasTop.height);
  ctxTouch.fillStyle = "#FFFFFF";
  ctxTouch.fillRect(0, 0, el.canvasTouch.width, el.canvasTouch.height);
}

function blitDsFbToImageData(srcU32, srcBase32, dstU32, layoutMode) {
  if (layoutMode === "vertical") {
    dstU32.set(srcU32.subarray(srcBase32, srcBase32 + NDS_W * NDS_H));
    return;
  }
  if (layoutMode === "book-right") {
    // 90° CCW: (sx, sy) -> (dx = sy, dy = 255 - sx) on 192x256
    for (let sy = 0; sy < NDS_H; sy++) {
      const rowOff = srcBase32 + sy * NDS_W;
      for (let sx = 0; sx < NDS_W; sx++) {
        dstU32[(255 - sx) * NDS_H + sy] = srcU32[rowOff + sx];
      }
    }
    return;
  }
  // book-left (90° CW): (sx, sy) -> (dx = 191 - sy, dy = sx) on 192x256
  for (let sy = 0; sy < NDS_H; sy++) {
    const rowOff = srcBase32 + sy * NDS_W;
    const dx = 191 - sy;
    for (let sx = 0; sx < NDS_W; sx++) {
      dstU32[sx * NDS_H + dx] = srcU32[rowOff + sx];
    }
  }
}

function activeFbBlitMode() {
  if (state.layout === "vertical") return "vertical";
  const gameLeft = Boolean(
    wasmMod &&
      typeof wasmMod._web_get_is_left_handed === "function" &&
      wasmMod._web_get_is_left_handed()
  );
  return gameLeft ? "book-left" : "book-right";
}

function renderScreens() {
  if (!wasmMod) {
    clearCanvases();
    return;
  }
  const powcnt1 = wasmMod._web_get_powcnt1() >>> 0;
  const mainOnTop = (powcnt1 & 0x8000) !== 0;

  const mainPtr32 = wasmMod._web_get_fb_main_ptr() >>> 2;
  const subPtr32 = wasmMod._web_get_fb_sub_ptr() >>> 2;

  const topSrc32 = mainOnTop ? mainPtr32 : subPtr32;
  const botSrc32 = mainOnTop ? subPtr32 : mainPtr32;

  const heapU32 = wasmMod.HEAPU32;
  const dstTop32 = new Uint32Array(imgDataTop.data.buffer);
  const dstTouch32 = new Uint32Array(imgDataTouch.data.buffer);
  const fbMode = activeFbBlitMode();

  blitDsFbToImageData(heapU32, topSrc32, dstTop32, fbMode);
  blitDsFbToImageData(heapU32, botSrc32, dstTouch32, fbMode);

  ctxTop.putImageData(imgDataTop, 0, 0);
  ctxTouch.putImageData(imgDataTouch, 0, 0);

  if (state.view === "dev") {
    el.labelTopEngine.textContent = mainOnTop ? "Main" : "Sub";
    el.labelTouchEngine.textContent = mainOnTop ? "Sub" : "Main";
  }
}

/* ======================================================================
   High-Frequency Stylus Sampling & Automatic Palm Rejection
   ====================================================================== */
function mapTouchEventToDs(ev) {
  const rect = el.canvasTouch.getBoundingClientRect();
  if (rect.width <= 0 || rect.height <= 0) return [0, 0];
  const nx = clamp((ev.clientX - rect.left) / rect.width, 0, 1);
  const ny = clamp((ev.clientY - rect.top) / rect.height, 0, 1);
  const fbMode = activeFbBlitMode();
  let dsX;
  let dsY;
  if (fbMode === "book-right") {
    // Inverse of 90° CCW (dx = sy, dy = 255 - sx)
    const dx = nx * (NDS_H - 1);
    const dy = ny * (NDS_W - 1);
    dsX = Math.round(255 - dy);
    dsY = Math.round(dx);
  } else if (fbMode === "book-left") {
    // Inverse of 90° CW (dx = 191 - sy, dy = sx) when game g_IsLeftHanded == 1
    const dx = nx * (NDS_H - 1);
    const dy = ny * (NDS_W - 1);
    dsX = Math.round(dy);
    dsY = Math.round(191 - dx);
  } else {
    dsX = Math.round(nx * (NDS_W - 1));
    dsY = Math.round(ny * (NDS_H - 1));
  }
  return [clamp(dsX, 0, 255), clamp(dsY, 0, 191)];
}

function shouldIgnoreWritingPointer(ev) {
  if (ev.pointerType !== "touch") return false;
  if (state.stylusMode === "pen-only") return true;
  if (state.stylusMode === "auto" && state.stylusPenDetected) return true;
  return false;
}

function clearTouchQueueAndRelease() {
  touchQueue.length = 0;
  activePointerId = null;
  activePointerType = null;
  touchDownNow = false;
  el.pageTouch.classList.remove("is-writing");
  if (wasmMod) {
    wasmMod._web_set_touch(0, touchLastX, touchLastY);
  }
}

function enqueueTouchPoint(down, x, y) {
  const last = touchQueue.length > 0 ? touchQueue[touchQueue.length - 1] : null;
  if (down === 1) {
    if (last && last.down === 1 && last.x === x && last.y === y) return;
    touchQueue.push({ down: 1, x, y });
    // Cap queued down-points to MAX_TOUCH_QUEUE so rapid 120–240 Hz stylus strokes
    // preserve curve fidelity without ever accumulating noticeable latency.
    let downCount = 0;
    for (let i = 0; i < touchQueue.length; i++) {
      if (touchQueue[i].down === 1) downCount++;
    }
    while (downCount > MAX_TOUCH_QUEUE) {
      // Drop the second-oldest down point to preserve initial contact & live tip
      let dropIdx = -1;
      for (let i = 0; i < touchQueue.length; i++) {
        if (touchQueue[i].down === 1) {
          dropIdx = i;
          break;
        }
      }
      if (dropIdx >= 0) {
        touchQueue.splice(dropIdx, 1);
        downCount--;
      } else {
        break;
      }
    }
  } else {
    // Always preserve release cleanly so quick taps are never stuck down
    if (last && last.down === 0) {
      last.x = x;
      last.y = y;
    } else {
      touchQueue.push({ down: 0, x, y });
    }
  }
}

function flushNextTouchForFrame() {
  if (!wasmMod) return;
  if (touchQueue.length > 0) {
    const pt = touchQueue.shift();
    touchLastX = pt.x;
    touchLastY = pt.y;
    wasmMod._web_set_touch(pt.down, pt.x, pt.y);
  } else if (!touchDownNow) {
    wasmMod._web_set_touch(0, touchLastX, touchLastY);
  }
}

function noteStylusDetected() {
  if (!state.stylusPenDetected) {
    state.stylusPenDetected = true;
    renderStylusUi();
  }
}

el.canvasTouch.addEventListener("pointerdown", (ev) => {
  ensureAudioStarted();
  if (!wasmMod || !state.rom || state.paused || state.trap) return;
  if (ev.pointerType === "mouse" && ev.button !== 0) return;

  if (ev.pointerType === "pen") {
    noteStylusDetected();
    // If a stray palm touch was active right as the pen landed, drop it immediately
    if (activePointerId !== null && activePointerType === "touch") {
      clearTouchQueueAndRelease();
    }
  }

  if (shouldIgnoreWritingPointer(ev)) return;
  if (activePointerId !== null) return;

  ev.preventDefault();
  try {
    el.canvasTouch.setPointerCapture(ev.pointerId);
  } catch {
    /* ignore */
  }
  activePointerId = ev.pointerId;
  activePointerType = ev.pointerType;
  touchDownNow = true;
  el.pageTouch.classList.add("is-writing");

  const [dsX, dsY] = mapTouchEventToDs(ev);
  touchLastX = dsX;
  touchLastY = dsY;
  enqueueTouchPoint(1, dsX, dsY);
});

el.canvasTouch.addEventListener("pointermove", (ev) => {
  if (ev.pointerType === "pen") {
    noteStylusDetected();
  }
  if (ev.pointerId !== activePointerId || !wasmMod || !state.rom || state.paused || state.trap) {
    return;
  }
  const coalesced = typeof ev.getCoalescedEvents === "function" ? ev.getCoalescedEvents() : null;
  const list = coalesced && coalesced.length > 0 ? coalesced : [ev];
  for (let i = 0; i < list.length; i++) {
    const [dsX, dsY] = mapTouchEventToDs(list[i]);
    touchLastX = dsX;
    touchLastY = dsY;
    enqueueTouchPoint(1, dsX, dsY);
  }
});

function onTouchRelease(ev) {
  if (ev.pointerId !== activePointerId) return;
  activePointerId = null;
  activePointerType = null;
  touchDownNow = false;
  el.pageTouch.classList.remove("is-writing");
  const [dsX, dsY] = mapTouchEventToDs(ev);
  touchLastX = dsX;
  touchLastY = dsY;
  enqueueTouchPoint(0, dsX, dsY);
}
el.canvasTouch.addEventListener("pointerup", onTouchRelease);
el.canvasTouch.addEventListener("pointercancel", onTouchRelease);
el.canvasTouch.addEventListener("lostpointercapture", onTouchRelease);
el.canvasTouch.addEventListener("contextmenu", (ev) => ev.preventDefault());

/* ======================================================================
   Instant SRAM Flush, Unload Guard, & Safe Backups
   ====================================================================== */
function readCurrentSramCopy() {
  if (!wasmMod) return null;
  const ptr = wasmMod._web_get_save_ptr();
  const size = wasmMod._web_get_save_size();
  return new Uint8Array(wasmMod.HEAPU8.subarray(ptr, ptr + size));
}

async function persistSaveToDb({ urgent = false } = {}) {
  if (!wasmMod) return;
  clearTimeout(sramDebounceTimer);
  sramDebounceTimer = 0;
  sramFirstDirtyAt = 0;
  sramDirtyPending = false;

  const copy = readCurrentSramCopy();
  if (!copy) return;
  wasmMod._web_clear_save_dirty();

  sramFlushInFlight++;
  try {
    await dbSet(KEY_SAV, copy);
    state.sram = "Saved";
    renderSramBadge();
    if (!urgent) {
      saveBackupSnapshot(copy, "Daily backup", { dailyOnce: true });
    }
  } catch (err) {
    console.warn("[brainage-web] IndexedDB SRAM flush failed:", err);
  } finally {
    sramFlushInFlight = Math.max(0, sramFlushInFlight - 1);
  }
}

function checkSramDirtyAfterStep() {
  if (!wasmMod || !wasmMod._web_is_save_dirty()) return;
  const now = performance.now();
  if (!sramDirtyPending) {
    sramDirtyPending = true;
    sramFirstDirtyAt = now;
    state.sram = "Dirty";
    renderSramBadge();
  }
  // Coalesce rapid multi-sector writes within 250ms, but never delay beyond 1s
  const elapsed = now - sramFirstDirtyAt;
  const delay = elapsed >= SRAM_MAX_WAIT_MS ? 0 : SRAM_DEBOUNCE_MS;
  clearTimeout(sramDebounceTimer);
  sramDebounceTimer = setTimeout(() => {
    persistSaveToDb({ urgent: false }).catch(() => {});
  }, delay);
}

function flushSramUrgently() {
  if (!wasmMod) return;
  if (sramDirtyPending || wasmMod._web_is_save_dirty()) {
    persistSaveToDb({ urgent: true }).catch(() => {});
  }
}

function suspendAudioForBackground() {
  resetAudioRing();
  if (audioNode) {
    audioNode.port.postMessage({ type: "mute", muted: true });
  }
  if (audioCtx && audioCtx.state === "running") {
    audioSuspendedForBg = true;
    audioCtx.suspend().catch(() => {});
  }
}

function resumeAudioFromBackground() {
  resetAudioRing();
  if (audioNode) {
    audioNode.port.postMessage({ type: "mute", muted: !state.sound });
  }
  if (audioSuspendedForBg && audioCtx && audioCtx.state === "suspended") {
    audioSuspendedForBg = false;
    audioCtx.resume().catch(() => {});
  }
}

document.addEventListener("visibilitychange", () => {
  if (document.visibilityState === "hidden") {
    tabHidden = true;
    if (rafId) {
      cancelAnimationFrame(rafId);
      rafId = 0;
    }
    flushSramUrgently();
    suspendAudioForBackground();
    syncWakeLock();
  } else {
    tabHidden = false;
    lastRafTime = performance.now();
    frameAccumMs = 0;
    resumeAudioFromBackground();
    syncWakeLock();
    if (running && !rafId && activeLoopTick) {
      rafId = requestAnimationFrame(activeLoopTick);
    }
  }
});

window.addEventListener("pagehide", () => {
  tabHidden = true;
  if (rafId) {
    cancelAnimationFrame(rafId);
    rafId = 0;
  }
  flushSramUrgently();
  suspendAudioForBackground();
});

window.addEventListener("beforeunload", (e) => {
  const dirty = Boolean(wasmMod && (sramDirtyPending || wasmMod._web_is_save_dirty()));
  if (dirty) {
    flushSramUrgently();
  }
  if (dirty || sramFlushInFlight > 0) {
    e.preventDefault();
    e.returnValue = "";
  }
});

/* ======================================================================
   System Inspector Diagnostics (Developer View)
   ====================================================================== */
const setText = (id, v) => {
  const n = document.getElementById(id);
  if (n && n.textContent !== v) n.textContent = v;
};
const setHex = (id, v) => {
  const n = document.getElementById(id);
  const html = `<span class="hx">0x</span>${v}`;
  if (n && n.innerHTML !== html) n.innerHTML = html;
};
const setBar = (id, frac) => {
  const n = document.getElementById(id);
  if (n) n.style.width = (clamp(frac, 0, 1) * 100).toFixed(1) + "%";
};

function countNonZero(ptr, size) {
  const u8 = wasmMod.HEAPU8;
  let nz = 0;
  for (let i = 0; i < size; i++) {
    if (u8[ptr + i] !== 0) nz++;
  }
  return nz;
}

function formatScene(id) {
  return SCENE_NAMES[id] ? `${id} (${SCENE_NAMES[id]})` : `${id}`;
}

function renderSramBadge() {
  const map = { Saved: "ok", Clean: "neutral", Dirty: "warn" };
  const s = map[state.sram] || "neutral";
  if (el.setSramStatus) {
    el.setSramStatus.dataset.state = s;
    el.setSramStatus.lastChild.textContent = state.sram;
  }
  const inspSram = $("#insp-sram");
  if (inspSram) {
    inspSram.dataset.state = s;
    inspSram.lastChild.textContent = state.sram;
  }
}

function drawSpark() {
  const c = el.spark;
  if (!c) return;
  const dpr = devicePixelRatio || 1;
  const w = Math.max(10, c.clientWidth);
  const h = c.clientHeight || 26;
  if (c.width !== Math.round(w * dpr)) {
    c.width = Math.round(w * dpr);
    c.height = Math.round(h * dpr);
  }
  const ctx = c.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, h);
  const cs = getComputedStyle(el.app);
  const lo = 56;
  const hi = 61;
  const yOf = (v) => h - 3 - ((clamp(v, lo, hi) - lo) / (hi - lo)) * (h - 6);
  ctx.strokeStyle = cs.getPropertyValue("--hair-strong");
  ctx.setLineDash([2, 3]);
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(0, Math.round(yOf(59.8)) + 0.5);
  ctx.lineTo(w, Math.round(yOf(59.8)) + 0.5);
  ctx.stroke();
  ctx.setLineDash([]);
  const n = fpsSpark.length;
  if (n < 2) return;
  ctx.strokeStyle = cs.getPropertyValue("--accent");
  ctx.lineWidth = 1.4;
  ctx.lineJoin = "round";
  ctx.beginPath();
  for (let i = 0; i < n; i++) {
    const x = (i / 119) * w;
    const y = yOf(fpsSpark[i]);
    if (i) ctx.lineTo(x, y);
    else ctx.moveTo(x, y);
  }
  ctx.stroke();
}

function updateInspector(forceFull = false) {
  const has = Boolean(state.rom && wasmMod);
  if (!has) {
    setText("insp-fps", "—");
    setText("insp-frame", "—");
    setText("insp-scene", "—");
    setText("insp-swap", "—");
    setHex("insp-dispcnt", "00000000");
    setHex("insp-dispcnt-sub", "00000000");
    setText("insp-vram", "0 / 671,744 B");
    setBar("insp-vram-bar", 0);
    setText("insp-pal", "0 / 2,048 B");
    setBar("insp-pal-bar", 0);
    setText("insp-oam", "0 / 2,048 B");
    setBar("insp-oam-bar", 0);
    setText("insp-nitro-files", "—");
    setText("insp-fs-calls", "—");
    setText("insp-fs-last", "—");
    setText("insp-audio", "—");
    renderSramBadge();
    drawSpark();
    return;
  }

  const frame = wasmMod._web_get_frame_count() >>> 0;
  const scene = wasmMod._web_get_current_scene();
  const powcnt1 = wasmMod._web_get_powcnt1() >>> 0;
  const dispcntMain = wasmMod._web_get_dispcnt_main() >>> 0;
  const dispcntSub = wasmMod._web_get_dispcnt_sub() >>> 0;
  const fsTotal = wasmMod._web_get_fs_file_count() >>> 0;
  const fsOpens = wasmMod._web_get_fs_open_count() >>> 0;
  const lastPath = wasmMod.UTF8ToString(wasmMod._web_get_last_fs_path());

  const hz = Math.round(currentDisplayHz || 60);
  setText(
    "insp-fps",
    running ? `${currentGameFps.toFixed(1)} fps · ${hz} Hz display` : `0.0 fps · ${hz} Hz display`
  );
  setText("insp-frame", fmt(frame));
  setText("insp-scene", formatScene(scene));
  setText("insp-swap", powcnt1 & 0x8000 ? "Main=Top, Sub=Touch" : "Main=Touch, Sub=Top");
  setHex("insp-dispcnt", dispcntMain.toString(16).padStart(8, "0").toUpperCase());
  setHex("insp-dispcnt-sub", dispcntSub.toString(16).padStart(8, "0").toUpperCase());
  setText("insp-nitro-files", `${fmt(fsTotal)} files`);
  setText("insp-fs-calls", fmt(fsOpens));
  setText("insp-fs-last", lastPath || "—");

  // Scan 656 KiB VRAM byte counts at ~4 Hz (or on step/pause/view switch)
  if (forceFull || frame % 15 === 0) {
    const vramSz = wasmMod._web_get_vram_size() >>> 0;
    const palSz = wasmMod._web_get_pal_size() >>> 0;
    const oamSz = wasmMod._web_get_oam_size() >>> 0;
    const vramNz = countNonZero(wasmMod._web_get_vram_ptr(), vramSz);
    const palNz = countNonZero(wasmMod._web_get_pal_ptr(), palSz);
    const oamNz = countNonZero(wasmMod._web_get_oam_ptr(), oamSz);
    setText("insp-vram", `${fmt(vramNz)} / ${fmt(vramSz)} B`);
    setBar("insp-vram-bar", vramSz ? vramNz / vramSz : 0);
    setText("insp-pal", `${fmt(palNz)} / ${fmt(palSz)} B`);
    setBar("insp-pal-bar", palSz ? palNz / palSz : 0);
    setText("insp-oam", `${fmt(oamNz)} / ${fmt(oamSz)} B`);
    setBar("insp-oam-bar", oamSz ? oamNz / oamSz : 0);

    const sdatOk = wasmMod._web_audio_get_stat(0) >>> 0;
    const activeSeq = wasmMod._web_audio_get_stat(9) >>> 0;
    const activeVox = wasmMod._web_audio_get_stat(10) >>> 0;
    const sr = audioCtx ? audioCtx.sampleRate : 0;
    const khz = sr ? `${sr % 1000 === 0 ? sr / 1000 : (sr / 1000).toFixed(1)} kHz` : "standby";
    setText(
      "insp-audio",
      sdatOk
        ? `${activeSeq} seq · ${activeVox} ch · ${khz}${state.sound ? "" : " · muted"}`
        : "Not loaded"
    );
  }

  renderSramBadge();

  if (fsOpens !== lastRenderedFsCount && fsOpens > fsLogClearedAtCount) {
    lastRenderedFsCount = fsOpens;
    const cnt = wasmMod._web_get_recent_fs_count() >>> 0;
    el.fsLog.textContent = "";
    for (let i = cnt - 1; i >= 0; i--) {
      const p = wasmMod.UTF8ToString(wasmMod._web_get_recent_fs_path(i));
      const li = document.createElement("li");
      const span = document.createElement("span");
      span.className = "p";
      span.title = p;
      const bdi = document.createElement("bdi");
      bdi.textContent = p;
      span.appendChild(bdi);
      li.appendChild(span);
      el.fsLog.appendChild(li);
    }
  }
  drawSpark();
}

/* ======================================================================
   WASM Runtime Boot, 59.8261 Hz Loop, & Trap Recovery
   ====================================================================== */
async function ensureWasmLoaded() {
  if (wasmMod) return wasmMod;
  const wasmBaseUrl = new URL("./wasm/", import.meta.url);
  const modImport = await import(new URL("brainage.js", wasmBaseUrl).href);
  const createBrainAgeModule = modImport.default;
  wasmMod = await createBrainAgeModule({
    locateFile: (p) => new URL(p, wasmBaseUrl).href,
  });
  return wasmMod;
}

async function loadManifest() {
  try {
    const res = await fetch(new URL("./wasm/nitrofs_manifest.json", import.meta.url).href);
    if (res.ok) {
      const m = await res.json();
      if (m.rom_sha256 || m.source_rom_sha256) {
        expectedRomSha = m.rom_sha256 || m.source_rom_sha256;
      }
    }
  } catch {
    /* keep canonical USA Rev 1 fallback SHA-256 */
  }
}

async function sha256Hex(uint8) {
  const digest = await crypto.subtle.digest("SHA-256", uint8);
  return Array.from(new Uint8Array(digest))
    .map((b) => b.toString(16).padStart(2, "0"))
    .join("");
}

function stopLoop() {
  running = false;
  activeLoopTick = null;
  if (rafId) {
    cancelAnimationFrame(rafId);
    rafId = 0;
  }
  clearTouchQueueAndRelease();
  resetAudioRing();
  syncWakeLock();
  if (state.view === "dev") updateInspector(true);
}

function handleRuntimeTrap(err) {
  stopLoop();
  flushSramUrgently();
  const frame = wasmMod ? wasmMod._web_get_frame_count() >>> 0 : 0;
  const scene = wasmMod ? formatScene(wasmMod._web_get_current_scene()) : "unknown";
  const msg = err && err.message ? err.message : String(err);
  const stackLines =
    err && err.stack
      ? err.stack
          .split("\n")
          .map((l) => l.trim())
          .filter((l) => l && l !== msg && !l.endsWith(msg))
          .slice(0, 8)
      : [];
  state.trap = {
    message: msg,
    frame,
    scene,
    stack: stackLines,
  };
  render.trapShown = false;
  console.error("[brainage-web WASM Trap]", state.trap, err);
  render();
}

const trapText = (t) =>
  `${t.message}\nframe ${fmt(t.frame)} · scene ${t.scene}${t.stack.length ? "\n\n" + t.stack.join("\n") : ""}`;

function startLoop() {
  if (!wasmMod || running || state.paused || state.trap) return;
  running = true;
  gameFramesCount = 0;
  displayFramesCount = 0;
  fpsLastTime = performance.now();
  lastRafTime = fpsLastTime;
  frameAccumMs = 0;
  syncWakeLock();

  const tick = (now) => {
    if (!running || tabHidden || document.visibilityState === "hidden") {
      rafId = 0;
      return;
    }
    try {
      const dt = Math.min(100, Math.max(0, now - lastRafTime));
      lastRafTime = now;
      frameAccumMs += dt;
      displayFramesCount++;

      let steps = 0;
      while (frameAccumMs >= DS_FRAME_MS && steps < MAX_STEPS_PER_RAF) {
        frameAccumMs -= DS_FRAME_MS;
        flushNextTouchForFrame();
        wasmMod._web_step_frame();
        net.stepFrame(wasmMod);
        checkSramDirtyAfterStep();
        pumpAudioFrame();
        steps++;
        gameFramesCount++;
      }
      // Drop leftover backlog if we hit MAX_STEPS_PER_RAF after a stall
      if (steps >= MAX_STEPS_PER_RAF && frameAccumMs >= DS_FRAME_MS) {
        frameAccumMs = 0;
      }

      if (steps > 0) {
        renderScreens();
      }

      const fpsDt = now - fpsLastTime;
      if (fpsDt >= 500) {
        currentGameFps = (gameFramesCount * 1000) / fpsDt;
        currentDisplayHz = (displayFramesCount * 1000) / fpsDt;
        gameFramesCount = 0;
        displayFramesCount = 0;
        fpsLastTime = now;
      }

      if (now - lastSparkSample >= 250) {
        lastSparkSample = now;
        fpsSpark.push(currentGameFps || DS_HZ);
        if (fpsSpark.length > 120) fpsSpark.shift();
      }

      if (state.view === "dev" && steps > 0 && now - lastInspectorPaint >= 120) {
        lastInspectorPaint = now;
        updateInspector(false);
      }

      if (running && !tabHidden && document.visibilityState !== "hidden") {
        rafId = requestAnimationFrame(tick);
      } else {
        rafId = 0;
      }
    } catch (err) {
      handleRuntimeTrap(err);
    }
  };
  activeLoopTick = tick;
  if (!tabHidden && document.visibilityState !== "hidden") {
    rafId = requestAnimationFrame(tick);
  }
}

async function mountAndBootRom(romBytes, romMeta, { showToast = false } = {}) {
  stopLoop();
  await ensureWasmLoaded();

  if (romHeapPtr) {
    wasmMod._web_free(romHeapPtr);
    romHeapPtr = 0;
  }
  romHeapPtr = wasmMod._web_alloc(romBytes.length);
  if (!romHeapPtr) {
    throw new Error("Failed to allocate WASM memory for ROM.");
  }
  wasmMod.HEAPU8.set(romBytes, romHeapPtr);

  const fileCount = wasmMod._web_mount_rom(romHeapPtr, romBytes.length);
  if (fileCount <= 0) {
    throw new Error(`Invalid NDS NitroFS header (code ${fileCount}).`);
  }

  // Restore saved 256 KiB SRAM from IndexedDB if present
  const cachedSav = await dbGet(KEY_SAV);
  const saveSize = wasmMod._web_get_save_size();
  if (cachedSav && cachedSav.byteLength === saveSize) {
    const savePtr = wasmMod._web_get_save_ptr();
    wasmMod.HEAPU8.set(new Uint8Array(cachedSav), savePtr);
    wasmMod._web_clear_save_dirty();
  }

  currentRomBytes = romBytes;
  if (audioCtx) {
    wasmMod._web_audio_init(audioCtx.sampleRate);
  }
  wasmMod._web_boot();
  net.attachWasm(
    wasmMod,
    () => state.layout === "book-left",
    () => flushSaveToStorage(true)
  );
  wasmMod._web_set_mic_enabled(state.mic === "active" ? 1 : 0);
  syncKeysToWasm();
  resetAudioRing();

  state.rom = {
    name: romMeta.name || "Brain Age (USA) (Rev 1).nds",
    size: romBytes.length,
    verified: romMeta.verified !== false,
    fileCount,
  };
  state.trap = null;
  state.paused = false;
  state.sram = cachedSav ? "Saved" : "Clean";
  state.gate = "ready";
  state.gateOpen = false;
  lastRenderedFsCount = -1;
  fsLogClearedAtCount = 0;
  fpsSpark.length = 0;

  renderScreens();
  render();
  renderBackupControls();
  renderFullscreenUi();
  startLoop();
  if (showToast) {
    toast(state.rememberRom ? "ROM verified · saved locally" : "ROM verified · loaded locally", "check");
  }
}

/* ======================================================================
   ROM Intake (Header Decode -> SHA-256 Verify -> Cache & Boot)
   ====================================================================== */
function chooseRom() {
  ensureAudioStarted();
  el.romInput.value = "";
  el.romInput.click();
}

function showMismatchCard({ displayName, cartridgeId, detail }) {
  state.gate = "mismatch";
  state.gateOpen = true;
  el.romFound.textContent = displayName;
  el.romFoundCode.textContent = cartridgeId;
  el.romExpected.textContent = EXPECTED_ROM_CODE;
  el.gateDetail.textContent = detail;
  render();
}

async function handleRomFile(file) {
  if (!file) return;
  if (/\.sav$/i.test(file.name)) {
    await importSaveFile(file);
    return;
  }

  closeSettings();
  state.gate = "verifying";
  state.gateOpen = true;
  el.verifyingTitle.textContent = "Verifying ROM locally…";
  el.gateFile.textContent = `${file.name} · ${fmtBytes(file.size)}`;
  render();

  try {
    // Step 1: Fast local header inspection on the first 512 bytes before full SHA-256
    const headSlice = new Uint8Array(await file.slice(0, 512).arrayBuffer());
    const header = parseNdsHeader(headSlice);
    if (!header.valid || !header.isTargetHeader) {
      showMismatchCard(header);
      if (state.view === "dev") {
        toast(`ROM mismatch: ${header.displayName}`, "alert");
      }
      return;
    }

    // Step 2: Full local Web Crypto SHA-256 verification
    const bytes = new Uint8Array(await file.arrayBuffer());
    const sha = await sha256Hex(bytes);
    if (sha !== expectedRomSha) {
      showMismatchCard({
        displayName: "Brain Age (USA Rev 1) — checksum mismatch",
        cartridgeId: `${header.cartridgeId} · SHA ${sha.slice(0, 12)}…`,
        detail:
          "Header matches Brain Age (USA Rev 1), but the SHA-256 checksum does not match a clean USA Rev 1 cartridge dump. Nothing was saved.",
      });
      if (state.view === "dev") {
        toast("ROM SHA-256 mismatch · nothing saved", "alert");
      }
      return;
    }

    // Step 3: Cache verified ROM in IndexedDB only when the user opted in
    const meta = { name: file.name, size: bytes.length, sha256: sha, verified: true };
    if (state.rememberRom) {
      await requestPersistentStorage();
      await dbSet(KEY_ROM, bytes);
      await dbSet(KEY_ROM_META, meta);
    } else {
      await dbDel(KEY_ROM);
      await dbDel(KEY_ROM_META);
    }

    state.gate = "success";
    render();
    await new Promise((r) => setTimeout(r, reducedMotion() ? 40 : 420));
    await mountAndBootRom(bytes, meta, { showToast: true });
  } catch (err) {
    showMismatchCard({
      displayName: "Could not read ROM file",
      cartridgeId: err?.message || "Read error",
      detail: "Unable to mount this file locally. Nothing was saved.",
    });
  }
}

el.romInput.addEventListener("change", () => handleRomFile(el.romInput.files?.[0]));
el.romRememberCheck?.addEventListener("change", () => setRememberRom(el.romRememberCheck.checked));
el.setRomRemember?.addEventListener("change", () => setRememberRom(el.setRomRemember.checked));
el.setFullscreenBtn?.addEventListener("click", () => toggleFullscreen());
el.fullscreenHintDismiss?.addEventListener("click", () => {
  el.fullscreenHint.classList.add("is-dismissed");
  persistFlag("fullscreenHintDismissed", true);
});
document.addEventListener("fullscreenchange", () => { renderFullscreenUi(); requestLayout(); });
document.addEventListener("webkitfullscreenchange", () => { renderFullscreenUi(); requestLayout(); });
el.savInput.addEventListener("change", () => importSaveFile(el.savInput.files?.[0]));

// Window-wide drag & drop
let dragDepth = 0;
const hasFiles = (e) => e.dataTransfer && Array.from(e.dataTransfer.types || []).includes("Files");
function setDragOver(on) {
  if (state.view === "dev") return;
  if (on && ["ready", "mismatch"].includes(state.gate)) {
    state.gate = "dragover";
    state.gateOpen = true;
  } else if (!on && state.gate === "dragover") {
    state.gate = "ready";
    state.gateOpen = false;
  }
  render();
}
window.addEventListener("dragenter", (e) => {
  if (!hasFiles(e)) return;
  e.preventDefault();
  if (++dragDepth === 1) setDragOver(true);
});
window.addEventListener("dragover", (e) => {
  if (!hasFiles(e)) return;
  e.preventDefault();
  e.dataTransfer.dropEffect = "copy";
});
window.addEventListener("dragleave", (e) => {
  if (!hasFiles(e)) return;
  dragDepth = Math.max(0, dragDepth - 1);
  if (!dragDepth) setDragOver(false);
});
window.addEventListener("drop", (e) => {
  if (!hasFiles(e)) return;
  e.preventDefault();
  dragDepth = 0;
  if (state.gate === "dragover") state.gate = "ready";
  handleRomFile(e.dataTransfer.files?.[0]);
});

/* ======================================================================
   Session Actions (Pause, Step, Reset, Clear ROM, Export/Import/Restore .sav)
   ====================================================================== */
function setPaused(p) {
  if (!state.rom || state.trap) return;
  state.paused = Boolean(p);
  if (state.paused) {
    stopLoop();
  } else {
    startLoop();
  }
  render();
}

function stepFrame() {
  if (!state.paused || !state.rom || !wasmMod || state.trap) return;
  try {
    flushNextTouchForFrame();
    wasmMod._web_step_frame();
    net.stepFrame(wasmMod);
    checkSramDirtyAfterStep();
    renderScreens();
    updateInspector(true);
    const f = $("#insp-frame");
    if (f) {
      f.classList.remove("flash");
      void f.offsetWidth;
      f.classList.add("flash");
    }
  } catch (err) {
    handleRuntimeTrap(err);
  }
}

async function resetGame(silent = false) {
  if (!currentRomBytes) return;
  await persistSaveToDb({ urgent: true });
  stopLoop();
  net.leave({ returnToMenu: false });
  net.detachWasm();
  const prevMeta = state.rom || { name: "Brain Age (USA) (Rev 1).nds", verified: true };
  wasmMod = null;
  romHeapPtr = 0;
  audioOutPtr = 0;
  micHeapPtr = 0;
  try {
    await mountAndBootRom(currentRomBytes, prevMeta, { showToast: false });
    if (!silent) toast("Game reset", "reset");
  } catch (err) {
    handleRuntimeTrap(err);
  }
}

async function clearRom() {
  if (wasmMod) {
    const curSram = readCurrentSramCopy();
    if (curSram && !isSramBlank(curSram)) {
      await persistSaveToDb({ urgent: true });
      await saveBackupSnapshot(curSram, "Before clearing ROM");
    }
  }
  stopLoop();
  net.leave({ returnToMenu: false });
  net.detachWasm();
  await dbDel(KEY_ROM);
  await dbDel(KEY_ROM_META);
  currentRomBytes = null;
  state.rom = null;
  state.trap = null;
  state.paused = false;
  state.gate = "ready";
  state.gateOpen = false;
  clearCanvases();
  closeSettings();
  render();
  renderBackupControls();
  toast("Cached ROM cleared from this device", "trash");
}

function exportSave() {
  if (!wasmMod || !state.rom) return;
  const bytes = readCurrentSramCopy();
  if (!bytes) return;
  const blob = new Blob([bytes], { type: "application/octet-stream" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = "brainage.sav";
  a.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
  toast("Save exported · brainage.sav (256 KiB)", "download");
}

async function importSaveFile(file) {
  if (!file || !wasmMod || !state.rom) return;
  try {
    const buf = new Uint8Array(await file.arrayBuffer());
    const expected = wasmMod._web_get_save_size();
    if (buf.length !== expected) {
      toast(`Save must be ${fmt(expected)} bytes (got ${fmt(buf.length)})`, "alert");
      return;
    }
    // Automatic pre-import safety backup before overwriting current SRAM
    const current = readCurrentSramCopy();
    if (current && !isSramBlank(current)) {
      await saveBackupSnapshot(current, "Before .sav import");
    }
    const ptr = wasmMod._web_get_save_ptr();
    wasmMod.HEAPU8.set(buf, ptr);
    wasmMod._web_clear_save_dirty();
    await dbSet(KEY_SAV, buf);
    state.sram = "Saved";
    renderSramBadge();
    toast(`Imported ${file.name} · restarting to load`, "upload");
    await resetGame(true);
  } catch (err) {
    toast(`Save import failed: ${err?.message || "error"}`, "alert");
  }
}

async function restoreSelectedBackup() {
  const id = el.setBackupSelect.value;
  if (!id || !wasmMod || !state.rom) return;
  try {
    const list = (await dbGet(KEY_SAV_BACKUPS)) || [];
    const target = list.find((b) => b.id === id);
    if (!target || !target.data) {
      toast("Selected backup not found", "alert");
      return;
    }
    const buf = new Uint8Array(target.data);
    const expected = wasmMod._web_get_save_size();
    if (buf.length !== expected) {
      toast("Backup size mismatch", "alert");
      return;
    }
    const current = readCurrentSramCopy();
    if (current && !isSramBlank(current)) {
      await saveBackupSnapshot(current, "Before restore");
    }
    const ptr = wasmMod._web_get_save_ptr();
    wasmMod.HEAPU8.set(buf, ptr);
    wasmMod._web_clear_save_dirty();
    await dbSet(KEY_SAV, buf);
    state.sram = "Saved";
    renderSramBadge();
    toast("Backup restored · restarting to load", "check");
    await resetGame(true);
  } catch (err) {
    toast(`Restore failed: ${err?.message || "error"}`, "alert");
  }
}

function copyText(str) {
  const done = () => toast("Copied diagnostic details", "copy");
  if (navigator.clipboard && window.isSecureContext) {
    return navigator.clipboard.writeText(str).then(done, () => fallbackCopy(str, done));
  }
  fallbackCopy(str, done);
}

function fallbackCopy(str, done) {
  const ta = document.createElement("textarea");
  ta.value = str;
  ta.setAttribute("readonly", "");
  ta.style.position = "fixed";
  ta.style.opacity = "0";
  document.body.appendChild(ta);
  ta.select();
  try {
    document.execCommand("copy");
    done();
  } catch {
    toast("Copy unavailable here", "alert");
  }
  ta.remove();
}

/* ======================================================================
   [KEEP] Settings Drawer / Bottom Sheet & Developer View Right Dock
   ====================================================================== */
let lastFocus = null;
const settingsOpen = () => state.view === "player" && el.settings.dataset.open === "true";

function openSettings() {
  if (state.view !== "player" || settingsOpen()) return;
  closeFeedback();
  lastFocus = document.activeElement;
  el.settings.dataset.open = "true";
  el.scrim.dataset.open = "true";
  el.settings.inert = false;
  el.btnSettings.setAttribute("aria-expanded", "true");
  syncScaleReadouts();
  setTimeout(() => el.settings.focus({ preventScroll: true }), 30);
}

function closeSettings() {
  if (el.settings.dataset.open !== "true") return;
  el.settings.dataset.open = "false";
  el.scrim.dataset.open = "false";
  el.settings.inert = true;
  el.settings.style.removeProperty("--sheet-dy");
  el.btnSettings.setAttribute("aria-expanded", "false");
  if (state.view === "player" && lastFocus && document.contains(lastFocus) && lastFocus.offsetParent !== null) {
    lastFocus.focus({ preventScroll: true });
  }
}

el.settings.inert = true;
$("#settings-close").addEventListener("click", closeSettings);
el.scrim.addEventListener("click", closeSettings);

/* ======================================================================
   Ceramic Frost Feedback Modal (POST /api/feedback + offline Copy Report)
   ====================================================================== */
let feedbackLastFocus = null;
let feedbackSubmitting = false;
const feedbackOpen = () => state.view === "player" && el.feedbackDialog.dataset.open === "true";

function collectFeedbackAppInfo() {
  const sceneId =
    wasmMod && typeof wasmMod._web_get_current_scene === "function"
      ? wasmMod._web_get_current_scene()
      : null;
  const sceneName = sceneId != null ? SCENE_NAMES[sceneId] || `0x${sceneId.toString(16)}` : "none";
  const netState = net.getState();
  const handedness =
    state.layout === "book-left"
      ? "left"
      : state.layout === "vertical"
      ? "vertical"
      : "right";
  const ua = navigator.userAgent || "";
  let platform = "web";
  if (/iPhone|iPad|iPod/i.test(ua)) platform = "iOS";
  else if (/Android/i.test(ua)) platform = "Android";
  else if (/Windows/i.test(ua)) platform = "Windows";
  else if (/Mac/i.test(ua)) platform = "macOS";
  else if (/Linux/i.test(ua)) platform = "Linux";

  return {
    scene: sceneId != null ? sceneId : -1,
    sceneName,
    handedness,
    mode: netState.mode || "calc30",
    viewport: `${window.innerWidth}x${window.innerHeight}`,
    platform,
    online: netState.queueCounts?.online === true || netState.status === "connected",
  };
}

function refreshFeedbackPreview() {
  const info = collectFeedbackAppInfo();
  const handLabel =
    info.handedness === "left"
      ? "Left hand"
      : info.handedness === "vertical"
      ? "Vertical"
      : "Right hand";
  el.fbInfoPreview.textContent = `${info.sceneName} · ${handLabel} · ${info.viewport}`;
}

function setFeedbackStatus(stateType, text, { showCopy = false } = {}) {
  if (!text) {
    el.fbStatus.hidden = true;
    el.fbStatus.textContent = "";
    el.fbStatus.removeAttribute("data-state");
    el.fbCopyReport.hidden = true;
    return;
  }
  el.fbStatus.dataset.state = stateType;
  el.fbStatus.textContent = text;
  el.fbStatus.hidden = false;
  el.fbCopyReport.hidden = !showCopy;
}

function getSelectedFeedbackCategory() {
  const checked = $('input[name="fb-category"]:checked', el.feedbackForm);
  return checked ? checked.value : "other";
}

function formatFeedbackCopyText() {
  const category = getSelectedFeedbackCategory();
  const message = el.fbMessage.value.trim();
  const contact = el.fbContact.value.trim();
  const lines = [
    `Brain Age Feedback (${category})`,
    `Message: ${message}`,
  ];
  if (contact) lines.push(`Contact: ${contact}`);
  if (el.fbIncludeInfo.checked) {
    lines.push(`App Info: ${JSON.stringify(collectFeedbackAppInfo())}`);
  }
  return lines.join("\n");
}

function openFeedback() {
  if (state.view !== "player" || feedbackOpen()) return;
  closeSettings();
  feedbackLastFocus = document.activeElement;
  refreshFeedbackPreview();
  el.fbCount.textContent = `${el.fbMessage.value.length} / 1000`;
  setFeedbackStatus("", "");
  el.feedbackDialog.dataset.open = "true";
  el.feedbackScrim.dataset.open = "true";
  el.feedbackDialog.inert = false;
  el.btnFeedback.setAttribute("aria-expanded", "true");
  clearTouchQueueAndRelease();
  setTimeout(() => el.fbMessage.focus({ preventScroll: true }), 40);
}

function closeFeedback() {
  if (el.feedbackDialog.dataset.open !== "true") return;
  el.feedbackDialog.dataset.open = "false";
  el.feedbackScrim.dataset.open = "false";
  el.feedbackDialog.inert = true;
  el.btnFeedback.setAttribute("aria-expanded", "false");
  if (
    state.view === "player" &&
    feedbackLastFocus &&
    document.contains(feedbackLastFocus) &&
    feedbackLastFocus.offsetParent !== null
  ) {
    feedbackLastFocus.focus({ preventScroll: true });
  }
}

el.feedbackDialog.inert = true;
el.feedbackClose.addEventListener("click", closeFeedback);
el.fbCancel.addEventListener("click", closeFeedback);
el.feedbackScrim.addEventListener("click", closeFeedback);
el.fbMessage.addEventListener("input", () => {
  el.fbCount.textContent = `${el.fbMessage.value.length} / 1000`;
});
el.fbCopyReport.addEventListener("click", () => {
  const report = formatFeedbackCopyText();
  const done = () => toast("Feedback report copied to clipboard", "copy");
  if (navigator.clipboard && window.isSecureContext) {
    navigator.clipboard.writeText(report).then(done, () => fallbackCopy(report, done));
  } else {
    fallbackCopy(report, done);
  }
});
el.feedbackDialog.addEventListener("keydown", (e) => {
  if (e.key !== "Tab" || state.view !== "player") return;
  const f = $$(
    'button:not([disabled]), input:not([disabled]):not([tabindex="-1"]), textarea:not([disabled]), select:not([disabled]), [tabindex]:not([tabindex="-1"])',
    el.feedbackDialog
  ).filter((n) => n.offsetParent !== null);
  if (!f.length) return;
  if (e.shiftKey && document.activeElement === f[0]) {
    e.preventDefault();
    f[f.length - 1].focus();
  } else if (!e.shiftKey && document.activeElement === f[f.length - 1]) {
    e.preventDefault();
    f[0].focus();
  }
});
el.feedbackForm.addEventListener("submit", async (e) => {
  e.preventDefault();
  if (feedbackSubmitting) return;
  const message = el.fbMessage.value.trim();
  const contact = el.fbContact.value.trim();
  if (message.length < 5) {
    setFeedbackStatus("warn", "Please enter at least 5 characters so we can help.");
    el.fbMessage.focus();
    return;
  }
  if (message.length > 1000) {
    setFeedbackStatus("warn", "Message must be 1000 characters or fewer.");
    el.fbMessage.focus();
    return;
  }

  const payload = {
    category: getSelectedFeedbackCategory(),
    message,
    contact,
    website: el.fbWebsite.value,
    appInfo: el.fbIncludeInfo.checked ? collectFeedbackAppInfo() : {},
  };

  feedbackSubmitting = true;
  el.fbSubmit.disabled = true;
  el.fbSubmit.textContent = "Sending…";
  setFeedbackStatus("", "");

  try {
    await net.submitFeedback(payload);
    el.fbMessage.value = "";
    el.fbContact.value = "";
    el.fbWebsite.value = "";
    el.fbCount.textContent = "0 / 1000";
    const defaultCat = $('input[name="fb-category"][value="bug"]', el.feedbackForm);
    if (defaultCat) defaultCat.checked = true;
    setFeedbackStatus("ok", "Thanks! Your feedback was sent.");
  } catch (err) {
    if (err && err.network) {
      setFeedbackStatus("danger", "Couldn't reach the feedback server right now.", { showCopy: true });
    } else {
      setFeedbackStatus("warn", err?.message || "Could not send feedback right now.", { showCopy: true });
    }
  } finally {
    feedbackSubmitting = false;
    el.fbSubmit.disabled = false;
    el.fbSubmit.textContent = "Send Feedback";
  }
});
el.settings.addEventListener("keydown", (e) => {
  if (e.key !== "Tab" || state.view !== "player") return;
  const f = $$(
    'button:not([disabled]), input:not([disabled]), select:not([disabled]), summary, a[href], [tabindex]:not([tabindex="-1"])',
    el.settings
  ).filter((n) => n.offsetParent !== null);
  if (!f.length) return;
  if (e.shiftKey && document.activeElement === f[0]) {
    e.preventDefault();
    f[f.length - 1].focus();
  } else if (!e.shiftKey && document.activeElement === f[f.length - 1]) {
    e.preventDefault();
    f[0].focus();
  }
});

// Swipe-down to dismiss the bottom sheet (phones, portrait)
(() => {
  let y0 = null;
  let dy = 0;
  let id = null;
  const zone = [$("#settings-grabber"), $(".settings-head")];
  const isSheet = () => mode() === "compact" && matchMedia("(orientation: portrait)").matches;
  zone.forEach((z) => {
    z.addEventListener("pointerdown", (e) => {
      if (!isSheet() || e.target.closest("button")) return;
      y0 = e.clientY;
      dy = 0;
      id = e.pointerId;
      z.setPointerCapture(id);
      el.settings.classList.add("is-dragging");
    });
    z.addEventListener("pointermove", (e) => {
      if (e.pointerId !== id) return;
      dy = Math.max(0, e.clientY - y0);
      el.settings.style.setProperty("--sheet-dy", dy + "px");
    });
    const end = (e) => {
      if (e.pointerId !== id) return;
      id = null;
      el.settings.classList.remove("is-dragging");
      if (dy > 90) closeSettings();
      else el.settings.style.removeProperty("--sheet-dy");
    };
    z.addEventListener("pointerup", end);
    z.addEventListener("pointercancel", end);
  });
})();

// Two-step confirmation for destructive buttons
function confirmable(btn, fn) {
  const label = btn.querySelector("span");
  const original = label ? label.textContent : "";
  let t = 0;
  const disarm = () => {
    btn.dataset.armed = "false";
    if (label) label.textContent = original;
  };
  btn.addEventListener("click", () => {
    if (btn.dataset.armed === "true") {
      clearTimeout(t);
      disarm();
      fn();
      return;
    }
    btn.dataset.armed = "true";
    if (label) label.textContent = btn.dataset.confirm || "Confirm";
    t = setTimeout(disarm, 3000);
  });
  btn.addEventListener("blur", () =>
    setTimeout(() => {
      if (document.activeElement !== btn) {
        clearTimeout(t);
        disarm();
      }
    }, 150)
  );
}

/* ---- Layout / handedness ---- */
function setLayout(next) {
  if (!ROTATION[next] || next === state.layout) return;
  const prev = state.layout;
  const flip = prev !== "vertical" && next !== "vertical" && !reducedMotion();
  const before = flip
    ? [el.pageTop.getBoundingClientRect(), el.pageTouch.getBoundingClientRect()]
    : null;
  state.layout = next;
  el.app.dataset.layout = next;
  if ((prev === "vertical") !== (next === "vertical")) {
    resizeCanvases();
  }
  clearTouchQueueAndRelease();
  layout();
  renderScreens();
  render();
  persist();
  if (flip) {
    [el.pageTop, el.pageTouch].forEach((p, i) => {
      const dx = before[i].left - p.getBoundingClientRect().left;
      p.animate([{ transform: `translateX(${dx}px)` }, { transform: "none" }], {
        duration: 420,
        easing: "cubic-bezier(.2,.8,.2,1)",
      });
    });
  } else if (!reducedMotion()) {
    el.shell.animate(
      [{ opacity: 0, transform: "scale(.985)" }, { opacity: 1, transform: "none" }],
      { duration: 280, easing: "cubic-bezier(.2,.8,.2,1)" }
    );
  }
}
$$('input[name="layout"]').forEach((r) =>
  r.addEventListener("change", () => r.checked && setLayout(r.value))
);

/* ---- Stylus Input (Palm Rejection) ---- */
function renderStylusUi() {
  $$('input[name="stylus"]').forEach((r) => (r.checked = r.value === state.stylusMode));
  if (state.stylusMode === "auto" && state.stylusPenDetected) {
    el.setStylusNote.hidden = false;
    el.setStylusNoteText.textContent = "Stylus detected — palm rejection active. ";
    el.setStylusReset.hidden = false;
  } else if (state.stylusMode === "pen-only") {
    el.setStylusNote.hidden = false;
    el.setStylusNoteText.textContent = "Finger touch ignored on the writing page.";
    el.setStylusReset.hidden = true;
  } else {
    el.setStylusNote.hidden = true;
  }
}

function setStylusMode(next) {
  if (!["auto", "off", "pen-only"].includes(next)) return;
  state.stylusMode = next;
  if (next === "off") state.stylusPenDetected = false;
  persist();
  renderStylusUi();
}
$$('input[name="stylus"]').forEach((r) =>
  r.addEventListener("change", () => r.checked && setStylusMode(r.value))
);
el.setStylusReset.addEventListener("click", () => {
  state.stylusPenDetected = false;
  renderStylusUi();
  toast("Finger input re-enabled until next stylus touch", "check");
});

/* ---- Appearance (Ceramic Frost Light / Dark) ---- */
function syncThemeColorMeta() {
  const isDark = state.theme === "dark";
  const themeMeta = $('meta[name="theme-color"]');
  if (themeMeta) themeMeta.setAttribute("content", isDark ? "#16191F" : "#EEF1F5");
  const iosBar = $('meta[name="apple-mobile-web-app-status-bar-style"]');
  if (iosBar) iosBar.setAttribute("content", isDark ? "black-translucent" : "default");
}
function setTheme(next) {
  state.theme = next === "dark" ? "dark" : "light";
  el.app.dataset.theme = state.theme;
  syncThemeColorMeta();
  persist();
  render();
}
$$('input[name="theme"]').forEach((r) =>
  r.addEventListener("change", () => r.checked && setTheme(r.value))
);

/* ---- Scale controls (Settings slider, presets, Resize Arc & Dev readout) ---- */
function fillRange(r) {
  const min = parseFloat(r.min) || 0;
  const max = parseFloat(r.max) || 100;
  r.style.setProperty("--fill", (((parseFloat(r.value) - min) / (max - min || 1)) * 100).toFixed(1) + "%");
}

function syncScaleReadouts() {
  if (!state.metrics) return;
  const s = state.metrics.s;
  const [pw, ph] = pageSize();
  const pxW = Math.round(pw * s);
  const pxH = Math.round(ph * s);
  const label = `${s.toFixed(2)}× · ${pxW}×${pxH}`;

  const r = el.setScale;
  const min = Math.min(1, state.fitMax);
  const max = Math.max(min, Math.floor(state.fitMax * 20) / 20);
  r.min = min.toFixed(2);
  r.max = max.toFixed(2);
  r.value = clamp(s, min, max).toFixed(2);
  fillRange(r);
  el.setScaleOut.textContent = label;
  $("#set-scale-native").disabled = state.fitMax < 1;
  $("#set-scale-2x").disabled = state.fitMax < 2;

  el.resizeReadout.textContent = label;
  el.resizeArc.setAttribute("aria-valuemin", String(Math.round(min * 100)));
  el.resizeArc.setAttribute("aria-valuemax", String(Math.round(state.fitMax * 100)));
  el.resizeArc.setAttribute("aria-valuenow", String(Math.round(s * 100)));

  el.devScale.textContent = `${s.toFixed(2)}× · ${pxW}×${pxH} per page (${
    pxW * (state.layout === "vertical" ? 1 : 2)
  }×${pxH * (state.layout === "vertical" ? 2 : 1)})`;
}

el.setScale.addEventListener("input", () => {
  state.scale = parseFloat(el.setScale.value);
  if (isFloatInteractive()) layoutFloat();
});
el.setScale.addEventListener("change", persist);
$("#set-scale-native").addEventListener("click", () => {
  state.scale = 1;
  animateBook();
  layoutFloat();
  persist();
});
$("#set-scale-2x").addEventListener("click", () => {
  state.scale = 2;
  animateBook();
  layoutFloat();
  persist();
});
$("#set-scale-fit").addEventListener("click", () => {
  state.scale = state.fitMax;
  animateBook();
  layoutFloat();
  persist();
});
$("#set-recenter").addEventListener("click", recenter);

/* ---- Audio / mic controls ---- */
async function setSound(on) {
  await ensureAudioStarted();
  state.sound = Boolean(on);
  if (audioNode) {
    audioNode.port.postMessage({ type: "mute", muted: !state.sound });
  }
  persist();
  render();
}

function setVolume(v) {
  state.volume = clamp(v, 0, 100);
  if (state.volume > 0 && !state.sound) state.sound = true;
  if (audioNode) {
    audioNode.port.postMessage({ type: "volume", value: state.volume / 100 });
    audioNode.port.postMessage({ type: "mute", muted: !state.sound });
  }
  render();
}
el.setSound.addEventListener("click", () => setSound(!state.sound));
el.setQueueTab?.addEventListener("click", () => {
  net.setQueueTabInGame(!net.getQueueTabInGame());
  el.setQueueTab.setAttribute("aria-checked", String(net.getQueueTabInGame()));
});
net.onStateChange((ns) => {
  if (el.setQueueTab && typeof ns.queueTabInGame === "boolean") {
    el.setQueueTab.setAttribute("aria-checked", String(ns.queueTabInGame));
  }
});
el.setVolume.addEventListener("input", () => {
  ensureAudioStarted();
  setVolume(parseInt(el.setVolume.value, 10));
});
el.setVolume.addEventListener("change", persist);

const micOn = () => state.mic === "active" || state.mic === "requesting";
el.setMic.addEventListener("click", () => {
  if (micOn()) disableMic("off");
  else enableMic();
});

/* ---- Developer View collapsible sidebars (Inspector Left · Settings Right) ---- */
function setDevPanels(inspectorOpenNext, settingsOpenNext) {
  state.devInspectorOpen = !!inspectorOpenNext;
  state.devSettingsOpen = !!settingsOpenNext;
  el.devView.dataset.inspector = state.devInspectorOpen ? "open" : "collapsed";
  el.devView.dataset.settings = state.devSettingsOpen ? "open" : "collapsed";
  el.devInspectorPanel.inert = !state.devInspectorOpen;
  el.devSettingsPanel.inert = !state.devSettingsOpen;
  el.devReopenInspector.setAttribute("aria-expanded", String(state.devInspectorOpen));
  el.devReopenSettings.setAttribute("aria-expanded", String(state.devSettingsOpen));
  persist();
  requestLayout();
  setTimeout(requestLayout, 130);
  setTimeout(requestLayout, 260);
}
el.devCollapseInspector.addEventListener("click", () => setDevPanels(false, state.devSettingsOpen));
el.devReopenInspector.addEventListener("click", () => setDevPanels(true, state.devSettingsOpen));
el.devCollapseSettings.addEventListener("click", () => setDevPanels(state.devInspectorOpen, false));
el.devReopenSettings.addEventListener("click", () => setDevPanels(state.devInspectorOpen, true));

/* ---- Session buttons ---- */
[el.setPause, el.devPause].forEach((b) => b.addEventListener("click", () => setPaused(!state.paused)));
$("#book-resume").addEventListener("click", () => setPaused(false));
el.devStep.addEventListener("click", stepFrame);
confirmable($("#set-reset"), () => {
  closeSettings();
  resetGame();
});
$("#dev-reset").addEventListener("click", () => resetGame());
[$("#set-sav-export"), $("#player-trap-export")].forEach((b) => b.addEventListener("click", exportSave));
$("#set-sav-import").addEventListener("click", () => {
  el.savInput.value = "";
  el.savInput.click();
});
confirmable(el.setBackupRestore, restoreSelectedBackup);
[$("#rom-choose"), $("#rom-retry"), $("#set-rom-replace")].forEach((b) =>
  b.addEventListener("click", chooseRom)
);
el.romCancel.addEventListener("click", () => {
  state.gate = "ready";
  state.gateOpen = false;
  render();
});
confirmable($("#set-rom-clear"), clearRom);
$("#player-trap-reset").addEventListener("click", () => resetGame());
$("#dev-trap-reset").addEventListener("click", () => resetGame());
$("#dev-trap-dismiss").addEventListener("click", () => el.devTrap.classList.remove("is-open"));
$("#dev-trap-copy").addEventListener("click", () => state.trap && copyText(trapText(state.trap)));
$("#insp-log-clear").addEventListener("click", () => {
  el.fsLog.textContent = "";
  if (wasmMod) fsLogClearedAtCount = wasmMod._web_get_fs_open_count() >>> 0;
});

/* ---- Views (re-parent single #book AND single #settings-body) ---- */
function setView(v) {
  if (state.view !== v) {
    cancelHold(false);
    cancelResize(false);
    cancelAllQuickbarHolds();
    closeSettings();
    closeFeedback();
    state.view = v;
    el.app.dataset.view = v;
    if (v === "dev") {
      el.devSlot.appendChild(el.book);
      el.devSettingsSlot.appendChild(el.settingsBody);
    } else {
      el.stage.insertBefore(el.book, el.stage.firstChild);
      el.settings.appendChild(el.settingsBody);
    }
    el.playerView.inert = v !== "player";
    el.devView.inert = v !== "dev";
  }
  setDevPanels(state.devInspectorOpen, state.devSettingsOpen);
  layout();
  render();
  if (v === "dev") {
    updateInspector(true);
    setTimeout(() => el.devView.focus({ preventScroll: true }), 30);
  } else {
    setTimeout(() => el.btnSettings.focus({ preventScroll: true }), 30);
  }
}
$("#set-dev-view").addEventListener("click", () => setView("dev"));
$("#dev-exit").addEventListener("click", () => setView("player"));

/* ======================================================================
   DS Button Keyboard Mapping (active-low REG_KEYINPUT & HW_BUTTON_XY_BUF)
   ====================================================================== */
const KEY_TO_KEYINPUT_BIT = {
  KeyZ: 0,        // A
  KeyX: 1,        // B
  ShiftLeft: 2,   // Select
  ShiftRight: 2,  // Select
  Enter: 3,       // Start
  NumpadEnter: 3, // Start
  ArrowRight: 4,  // Right
  ArrowLeft: 5,   // Left
  ArrowUp: 6,     // Up
  ArrowDown: 7,   // Down
  KeyW: 8,        // R
  KeyQ: 9,        // L
};

const KEY_TO_EXTKEY_BIT = {
  KeyS: 0, // X
  KeyA: 1, // Y
};

const KEY_VISUAL_MAP = {
  KeyZ: "z",
  KeyX: "x",
  KeyS: "s",
  KeyA: "a",
  KeyQ: "q",
  KeyW: "w",
  Enter: "enter",
  NumpadEnter: "enter",
  ShiftLeft: "shift",
  ShiftRight: "shift",
  ArrowUp: "arrows",
  ArrowDown: "arrows",
  ArrowLeft: "arrows",
  ArrowRight: "arrows",
};

let heldKeyInputMask = 0x03ff; // 1 = released, 0 = pressed
let heldExtKeyMask = 0x007f;   // bit 15 = 0 (hinge open)

function syncKeysToWasm() {
  if (!wasmMod) return;
  wasmMod._web_set_keys(heldKeyInputMask, heldExtKeyMask);
}

const isField = (t) => t && t.closest('input, select, textarea, [contenteditable="true"]');
function keyVisual(code, down) {
  const k = KEY_VISUAL_MAP[code];
  if (!k) return;
  $$(`kbd[data-key="${k}"]`).forEach((n) => n.classList.toggle("is-down", down));
}

window.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    if (drag.phase === "dragging") {
      revertDrag();
      return;
    }
    if (drag.phase === "pressing") {
      cancelHold(false);
      return;
    }
    if (resize.phase === "resizing") {
      cancelResize(true);
      return;
    }
    if (resize.phase === "pressing") {
      cancelResize(false);
      return;
    }
    if (feedbackOpen()) {
      closeFeedback();
      return;
    }
    if (settingsOpen()) {
      closeSettings();
      return;
    }
  }
  if (e.key === "F10" && state.view === "dev") {
    e.preventDefault();
    stepFrame();
    return;
  }
  if (isField(e.target) || settingsOpen() || feedbackOpen() || gateVisible()) return;
  if (net.handleKeyboardEvent(e)) return;
  if ((e.key === "Enter" || e.key === " ") && e.target.closest("button, summary, a")) return;
  if ((e.target === el.movePill || e.target === el.resizeArc) && e.key.startsWith("Arrow")) return;

  ensureAudioStarted();
  let handled = false;
  if (e.code in KEY_TO_KEYINPUT_BIT) {
    heldKeyInputMask &= ~(1 << KEY_TO_KEYINPUT_BIT[e.code]);
    handled = true;
  } else if (e.code in KEY_TO_EXTKEY_BIT) {
    heldExtKeyMask &= ~(1 << KEY_TO_EXTKEY_BIT[e.code]);
    handled = true;
  }
  if (handled) {
    e.preventDefault();
    keyVisual(e.code, true);
    syncKeysToWasm();
  }
});

window.addEventListener("keyup", (e) => {
  let handled = false;
  if (e.code in KEY_TO_KEYINPUT_BIT) {
    heldKeyInputMask |= 1 << KEY_TO_KEYINPUT_BIT[e.code];
    handled = true;
  } else if (e.code in KEY_TO_EXTKEY_BIT) {
    heldExtKeyMask |= 1 << KEY_TO_EXTKEY_BIT[e.code];
    handled = true;
  }
  if (handled) {
    keyVisual(e.code, false);
    syncKeysToWasm();
  }
});

window.addEventListener("blur", () => {
  heldKeyInputMask = 0x03ff;
  heldExtKeyMask = 0x007f;
  syncKeysToWasm();
  clearTouchQueueAndRelease();
  cancelAllQuickbarHolds();
  $$("kbd.is-down").forEach((n) => n.classList.remove("is-down"));
});

/* ---- Hints & Toasts ---- */
const rotateHint = $("#rotate-hint");
if (store.get().rotateHintDismissed) rotateHint.classList.add("is-dismissed");
$("#rotate-hint-dismiss").addEventListener("click", () => {
  rotateHint.classList.add("is-dismissed");
  persistFlag("rotateHintDismissed", true);
});
function maybeCoachMark() {
  if (store.get().hintSeen || !isFloatInteractive() || gateVisible()) return;
  persistFlag("hintSeen", true);
  setTimeout(() => flashHint(null, 4000), 700);
}

function toast(msg, icon = "check") {
  const t = document.createElement("div");
  t.className = "toast";
  t.innerHTML = `<svg class="icon" aria-hidden="true"><use href="#i-${icon}"/></svg><span></span>`;
  t.lastChild.textContent = msg;
  el.toastRegion.appendChild(t);
  while (el.toastRegion.children.length > 3) el.toastRegion.firstChild.remove();
  setTimeout(() => {
    t.classList.add("is-leaving");
    setTimeout(() => t.remove(), 260);
  }, 2600);
}

/* ======================================================================
   [KEEP] Render: state -> DOM (single source of truth)
   ====================================================================== */
function render() {
  const a = el.app.dataset;
  a.layout = state.layout;
  a.theme = state.theme;
  a.rom = state.rom ? "loaded" : "none";
  const gateWasOpen = a.gate === "open";
  a.gate = gateVisible() ? "open" : "closed";
  if (gateWasOpen && a.gate === "closed") {
    requestLayout();
    setTimeout(maybeCoachMark, 400);
  }

  // gate
  el.gate.dataset.state = state.gate;
  el.romCancel.hidden = !state.rom;

  // layout & dorsal hand quick button
  $$('[data-bind="rotation"]').forEach((n) => (n.textContent = ROTATION[state.layout]));
  $$('input[name="layout"]').forEach((r) => (r.checked = r.value === state.layout));
  const isLeft = state.layout === "book-left";
  el.btnHand.dataset.hand = isLeft ? "left" : "right";
  el.btnHand.setAttribute(
    "aria-label",
    `${
      isLeft
        ? "Left-handed (90° CW)"
        : state.layout === "vertical"
        ? "Vertical (0°)"
        : "Right-handed (90° CCW)"
    }. Hold to switch hand.`
  );
  renderStylusUi();

  // appearance (Light / Dark selector lives inside Settings)
  $$('input[name="theme"]').forEach((r) => (r.checked = r.value === state.theme));

  // sound
  el.btnSound.setAttribute("aria-pressed", String(state.sound));
  el.btnSound.setAttribute(
    "aria-label",
    state.sound ? "Sound on. Hold to mute." : "Sound muted. Hold to unmute."
  );
  el.setSound.setAttribute("aria-checked", String(state.sound));
  if (el.setQueueTab) el.setQueueTab.setAttribute("aria-checked", String(net.getQueueTabInGame()));
  if (+el.setVolume.value !== state.volume) el.setVolume.value = String(state.volume);
  fillRange(el.setVolume);
  el.setVolume.style.opacity = state.sound ? "" : ".5";
  el.setVolumeOut.textContent = state.sound ? `${state.volume}%` : "Muted";

  // mic (opt-in)
  const micLabels = {
    off: "Off",
    requesting: "Requesting…",
    active: "Active",
    denied: "Permission needed",
  };
  el.setMic.setAttribute("aria-checked", String(micOn()));
  el.setMicStatus.dataset.state = state.mic;
  el.setMicStatus.lastChild.textContent = micLabels[state.mic];
  el.setMicMeter.dataset.off = String(state.mic !== "active");

  // session
  for (const b of [el.setPause, el.devPause]) {
    b.classList.toggle("is-paused", state.paused);
    b.querySelector("span").textContent = state.paused ? "Resume" : "Pause";
    b.disabled = !state.rom || !!state.trap;
  }
  el.devStep.disabled = !state.paused || !state.rom || !!state.trap;
  ["set-reset", "dev-reset", "set-sav-export", "set-sav-import"].forEach(
    (id) => ($("#" + id).disabled = !state.rom)
  );
  el.setBackupRestore.disabled = !state.rom || state.backups.length === 0;
  el.book.classList.toggle("is-paused", state.paused && !state.trap);

  // rom & sram
  const romName = state.rom ? state.rom.name : "No ROM loaded";
  el.setRomName.textContent = romName;
  el.setRomName.title = romName;
  $("#set-rom-replace").textContent = state.rom ? "Replace ROM…" : "Choose ROM…";
  $("#set-rom-clear").disabled = !state.rom;
  renderSramBadge();

  // trap
  el.playerTrap.classList.toggle("is-open", !!state.trap && state.view === "player");
  if (state.trap) {
    $("#player-trap-pre").textContent = trapText(state.trap);
    $("#dev-trap-msg").textContent = state.trap.message;
    $("#dev-trap-meta").textContent = `frame ${fmt(state.trap.frame)} · scene ${state.trap.scene} · emulation halted`;
    $("#dev-trap-stack").textContent = state.trap.stack.join("\n");
    if (!render.trapShown) el.devTrap.classList.add("is-open");
    render.trapShown = true;
  } else {
    el.devTrap.classList.remove("is-open");
    render.trapShown = false;
  }

  if (state.view === "dev") updateInspector(true);
}

/* ======================================================================
   Startup: Initialize UI, Register SW, & Auto-Boot Cached ROM from IDB
   ====================================================================== */
el.app.dataset.layout = state.layout;
el.app.dataset.theme = state.theme;
syncThemeColorMeta();
el.devView.inert = true;
el.devView.dataset.inspector = state.devInspectorOpen ? "open" : "collapsed";
el.devView.dataset.settings = state.devSettingsOpen ? "open" : "collapsed";
resizeCanvases();
clearCanvases();
layout();
render();
applyGitHubLinks();
renderPwaInstallUi();
refreshStorageStatus();
registerServiceWorker();

(async function init() {
  await loadManifest();
  await loadBackupsMeta();

  try {
    const cached = saved.rememberRom === false ? null : await dbGet(KEY_ROM);
    if (cached && cached.byteLength > 0x200) {
      if (!state.rememberRom) {
        state.rememberRom = true;
        persist();
        renderRememberRomUi();
      }
      const meta = (await dbGet(KEY_ROM_META)) || {
        name: "Brain Age (USA) (Rev 1).nds",
        size: cached.byteLength,
        verified: true,
      };
      state.gate = "verifying";
      el.verifyingTitle.textContent = "Opening cached ROM…";
      el.gateFile.textContent = `${meta.name} · ${fmtBytes(cached.byteLength)}`;
      render();
      await mountAndBootRom(new Uint8Array(cached), meta, { showToast: false });
      return;
    }
  } catch (err) {
    console.warn("[brainage-web] Cached ROM auto-boot failed:", err);
  }
  state.gate = "ready";
  state.gateOpen = false;
  render();
})();
