/**
 * Brain Age Multiplayer — Browser WebSocket Client & Native DS Lobby Plumbing.
 *
 * Bridges the Cloudflare Workers + Durable Objects backend (`server/`) to the
 * WASM runtime's `web_net_*` and `web_lobby_*` exports with zero external
 * dependencies and zero browser side-drawer UI.
 */

const SERVER_URL_STORAGE_KEY = "brainage.mp.serverUrl";
const PLAYER_NAME_STORAGE_KEY = "brainage_mp_name";
const QUEUE_TAB_PREF_KEY = "brainage.mp.queueTabInGame";
const QUEUE_TAB_Y_KEY = "brainage.mp.queueTabY";

// Production Worker endpoint placeholder (overridable via ?server=... or setServerUrl)
export const PROTOCOL_VERSION = 1;
export const DEFAULT_CLIENT_TAG = "byor";
export const DEFAULT_PROD_SERVER_URL = "https://brainage-multiplayer-server.workers.dev";
export const DEFAULT_LOCAL_SERVER_URL = "http://127.0.0.1:8787";

const PING_INTERVAL_MS = 3000;
const QUEUE_POLL_INTERVAL_MS = 5000;
const BG_QUEUE_POLL_INTERVAL_MS = 20000;
const STATUS_RACING = 0;
const STATUS_LEFT = 3;
const SCORE_LEFT = 0xffff;
const SCENE_TITLE = 3;
const SCENE_WIRELESS_MENU = 8;

// Match web_lobby.h constants
const LOBBY_NET_IDLE = 0;
const LOBBY_NET_CONNECTING = 1;
const LOBBY_NET_WAITING = 2;
const LOBBY_NET_COUNTDOWN = 3;
const LOBBY_NET_RACING = 4;
const LOBBY_NET_RESULTS = 5;
const LOBBY_NET_ERROR = 6;

const LOBBY_ACT_JOIN_PUBLIC = 1;
const LOBBY_ACT_CREATE_PRIV = 2;
const LOBBY_ACT_JOIN_PRIV = 3;
const LOBBY_ACT_SET_READY = 4;
const LOBBY_ACT_HOST_START = 5;
const LOBBY_ACT_COPY_LINK = 6;
const LOBBY_ACT_SET_NAME = 7;
const LOBBY_ACT_PLAY_AGAIN = 8;
const LOBBY_ACT_LEAVE = 9;
const LOBBY_ACT_MINIMIZE_BG = 10;

// Match game_queue_ui.h constants
const QUI_PHASE_IDLE = 0;
const QUI_PHASE_CONNECTING = 1;
const QUI_PHASE_QUEUED = 2;
const QUI_PHASE_MATCH_FOUND = 3;
const QUI_PHASE_MISSED = 4;
const QUI_PHASE_ERROR = 5;

const QUI_ACT_QUEUE_BG = 1;
const QUI_ACT_ACCEPT_MATCH = 2;
const QUI_ACT_DECLINE_MATCH = 3;
const QUI_ACT_OPEN_LOBBY = 4;
const QUI_ACT_LEAVE_QUEUE = 5;
const QUI_ACT_CREATE_PRIV = 6;
const QUI_ACT_JOIN_CODE = 7;
const QUI_ACT_SET_NAME = 8;
const QUI_ACT_CLEAR_MISSED = 9;
const QUI_ACT_REFRESH_POLL = 10;
const QUI_ACT_SET_TAB_PREF = 11;
const QUI_ACT_SET_TAB_Y = 12;

const encoder = new TextEncoder();
const decoder = new TextDecoder();

function isLocalHostname(hostname) {
  return (
    hostname === "localhost" ||
    hostname === "127.0.0.1" ||
    hostname === "[::1]" ||
    hostname.endsWith(".local")
  );
}

function normalizeHttpUrl(raw) {
  if (!raw || typeof raw !== "string") return null;
  const trimmed = raw.trim();
  if (!trimmed) return null;
  try {
    const u = new URL(trimmed);
    if (u.protocol !== "http:" && u.protocol !== "https:") return null;
    return `${u.origin}${u.pathname}`.replace(/\/+$/, "");
  } catch {
    return null;
  }
}

function sanitizeClientTag(value) {
  const cleaned = String(value ?? "")
    .trim()
    .toLowerCase()
    .replace(/[^a-z0-9_-]/g, "")
    .slice(0, 24);
  return cleaned.length > 0 ? cleaned : DEFAULT_CLIENT_TAG;
}

// Optional CI-injected config (written by build_wasm.py --mp-server-url / --client-tag into gitignored web/wasm/mp-config.js)
const MP_CONFIG = await import("./wasm/mp-config.js").catch(() => null);
const CONFIGURED_PROD_SERVER_URL = normalizeHttpUrl(MP_CONFIG?.MP_SERVER_URL ?? MP_CONFIG?.serverUrl);
const CONFIGURED_CLIENT_TAG = sanitizeClientTag(MP_CONFIG?.clientTag ?? MP_CONFIG?.MP_CLIENT_TAG);

function resolveInitialClientTag() {
  try {
    const params = new URLSearchParams(window.location.search);
    const fromQuery = params.get("client");
    if (fromQuery && fromQuery.trim()) {
      return sanitizeClientTag(fromQuery);
    }
  } catch {
    /* ignore */
  }
  return CONFIGURED_CLIENT_TAG || DEFAULT_CLIENT_TAG;
}

function resolveInitialServerUrl() {
  try {
    const params = new URLSearchParams(window.location.search);
    const fromQuery = normalizeHttpUrl(params.get("server"));
    if (fromQuery) return fromQuery;
  } catch {
    /* ignore */
  }
  try {
    const fromStore = normalizeHttpUrl(localStorage.getItem(SERVER_URL_STORAGE_KEY));
    if (fromStore) return fromStore;
  } catch {
    /* private mode */
  }
  try {
    if (isLocalHostname(window.location.hostname) || window.location.protocol === "file:") {
      return DEFAULT_LOCAL_SERVER_URL;
    }
  } catch {
    /* ignore */
  }
  return CONFIGURED_PROD_SERVER_URL || DEFAULT_PROD_SERVER_URL;
}

function parsePendingInviteCode() {
  try {
    const params = new URLSearchParams(window.location.search);
    const raw = (params.get("room") || "").trim().toUpperCase();
    if (/^[23456789ABCDEFGHJKMNPQRSTUVWXYZ]{4}$/.test(raw)) {
      return raw;
    }
  } catch {
    /* ignore */
  }
  return null;
}

function loadSavedPlayerName() {
  try {
    const raw = localStorage.getItem(PLAYER_NAME_STORAGE_KEY);
    if (raw && typeof raw === "string") {
      return sanitizeClientName(raw);
    }
  } catch {
    /* private mode */
  }
  return "Player";
}

function savePlayerName(name) {
  try {
    localStorage.setItem(PLAYER_NAME_STORAGE_KEY, name);
  } catch {
    /* private mode */
  }
}

function toWsUrl(httpBase, wsPath, queryObj) {
  const u = new URL(httpBase);
  const proto = u.protocol === "https:" ? "wss:" : "ws:";
  const basePath = u.pathname.replace(/\/+$/, "");
  const cleanPath = wsPath.startsWith("/") ? wsPath : `/${wsPath}`;
  const qs = new URLSearchParams();
  for (const [k, v] of Object.entries(queryObj || {})) {
    if (v !== undefined && v !== null && String(v) !== "") {
      qs.set(k, String(v));
    }
  }
  const suffix = qs.toString() ? `?${qs.toString()}` : "";
  return `${proto}//${u.host}${basePath}${cleanPath}${suffix}`;
}

function rttToLinkLevel(rttMs) {
  if (!Number.isFinite(rttMs) || rttMs < 0) return 3;
  if (rttMs < 60) return 3;
  if (rttMs < 150) return 2;
  if (rttMs < 300) return 1;
  return 0;
}

function sanitizeClientName(name) {
  if (typeof name !== "string") return "Player";
  const cleaned = name
    .replace(/[\u0000-\u001f\u007f]/g, "")
    .trim()
    .slice(0, 10);
  return cleaned || "Player";
}

function clampFavColor(c) {
  const n = Number(c);
  if (!Number.isFinite(n)) return 2;
  return Math.max(0, Math.min(15, Math.floor(n)));
}

function withWasmCString(mod, str, fn) {
  const bytes = encoder.encode(String(str || ""));
  const ptr = mod._web_alloc(bytes.length + 1);
  if (!ptr) return;
  try {
    mod.HEAPU8.set(bytes, ptr);
    mod.HEAPU8[ptr + bytes.length] = 0;
    return fn(ptr);
  } finally {
    mod._web_free(ptr);
  }
}

function readWasmCString(mod, ptr) {
  if (!mod || !ptr) return "";
  const heap = mod.HEAPU8;
  let end = ptr;
  while (end < heap.length && heap[end] !== 0) end++;
  return decoder.decode(heap.subarray(ptr, end));
}

function copyTextToClipboard(text) {
  if (navigator.clipboard && typeof navigator.clipboard.writeText === "function") {
    return navigator.clipboard.writeText(text).catch(() => fallbackCopyText(text));
  }
  return Promise.resolve(fallbackCopyText(text));
}

function fallbackCopyText(text) {
  try {
    const ta = document.createElement("textarea");
    ta.value = text;
    ta.setAttribute("readonly", "");
    ta.style.position = "fixed";
    ta.style.opacity = "0";
    ta.style.pointerEvents = "none";
    document.body.appendChild(ta);
    ta.select();
    document.execCommand("copy");
    document.body.removeChild(ta);
  } catch {
    /* headless / clipboard blocked */
  }
}

export function createBrainAgeNet() {
  let serverUrl = resolveInitialServerUrl();
  const clientTag = resolveInitialClientTag();
  let wasmMod = null;
  let getIsLeftHanded = () => false;

  let ws = null;
  let pingTimer = null;
  let launchTimer = null;
  let autoDeclineTimer = null;
  let queuePollTimer = null;
  let queuePollIntervalMs = 0;
  let queuePollSeq = 0;
  let desiredBgPollMode = "off"; // "off" | "idle" | "fast"
  let lastSceneId = -1;
  let lastLobbySubState = -1;
  let lastQueueUiOpen = 0;
  let lastQueueSyncSec = -1;
  let onBeforeMatchJump = null;
  let intentionalClose = false;

  let inWasmMatch = false;
  let lastLocalSeq = 0;
  let lastProgressSent = -1;
  let finishSent = false;
  let lastDnfGraceSec = -1;
  let lastLobbyCountdownSec = -1;
  let inviteAutoEntered = false;
  let lastCopiedUrl = null;
  let myProfile = { name: loadSavedPlayerName(), favColor: 2 };

  const listeners = new Set();

  function loadQueueTabPref() {
    try {
      const v = localStorage.getItem(QUEUE_TAB_PREF_KEY);
      if (v === "0" || v === "false") return false;
    } catch {
      /* ignore */
    }
    return true;
  }

  function saveQueueTabPref(enabled) {
    try {
      localStorage.setItem(QUEUE_TAB_PREF_KEY, enabled ? "1" : "0");
    } catch {
      /* ignore */
    }
  }

  function loadQueueTabY() {
    try {
      const raw = localStorage.getItem(QUEUE_TAB_Y_KEY);
      if (raw !== null && raw !== "") {
        const n = Number(raw);
        if (Number.isFinite(n)) {
          return Math.max(3, Math.min(227, Math.round(n)));
        }
      }
    } catch {
      /* ignore */
    }
    return 3;
  }

  function saveQueueTabY(y) {
    try {
      localStorage.setItem(QUEUE_TAB_Y_KEY, String(Math.max(3, Math.min(227, Math.round(y)))));
    } catch {
      /* ignore */
    }
  }

  let queueTabInGame = loadQueueTabPref();
  let queueTabY = loadQueueTabY();

  function setQueueTabY(y) {
    const clamped = Math.max(3, Math.min(227, Math.round(Number(y) || 3)));
    queueTabY = clamped;
    saveQueueTabY(clamped);
    if (wasmMod && typeof wasmMod._web_queue_set_tab_y === "function") {
      wasmMod._web_queue_set_tab_y(clamped);
    }
    return clamped;
  }

  function setQueueTabInGame(enabled) {
    const next = Boolean(enabled);
    queueTabInGame = next;
    state.queueTabInGame = next;
    saveQueueTabPref(next);
    if (wasmMod && typeof wasmMod._web_queue_set_tab_in_game === "function") {
      wasmMod._web_queue_set_tab_in_game(next ? 1 : 0);
    }
    emit();
    return next;
  }

  function getQueueTabInGame() {
    return queueTabInGame;
  }

  const state = {
    serverUrl,
    clientTag,
    protocolVersion: PROTOCOL_VERSION,
    pendingInviteCode: parsePendingInviteCode(),
    status: "idle", // "idle" | "connecting" | "connected" | "disconnected" | "error"
    error: null,
    roomCode: null,
    isPrivate: false,
    mode: "calc30",
    questionCount: 30,
    phase: "idle", // "idle" | "waiting" | "countdown" | "racing" | "results"
    myAid: -1,
    hostAid: -1,
    activeMask: 0,
    matchSeed: 0,
    countdownEndsAt: null,
    serverStartMs: null,
    dnfEndsAt: null,
    rttMs: null,
    clockOffsetMs: 0,
    linkLevel: 3,
    roster: [],
    standings: [],
    lastFinishRejected: null,
    queueCounts: { online: null, calc30: 0, calc50: 0, calc100: 0 },
    backgroundQueue: false,
    backgroundAccepted: false,
    queueStartedAt: null,
    autoDeclineAt: null,
    autoDeclineTotalMs: 0,
    matchFoundSeq: 0,
    missedMatch: null,
    sceneId: -1,
    lobbySubState: -1,
    queueTabInGame,
  };

  function getState() {
    return {
      ...state,
      playerName: myProfile.name,
      lastCopiedUrl,
      isHost: state.myAid >= 0 && state.myAid === state.hostAid,
      queueCounts: { ...state.queueCounts },
      missedMatch: state.missedMatch ? { ...state.missedMatch } : null,
      roster: state.roster.map((p) => ({ ...p })),
      standings: state.standings.map((s) => ({ ...s })),
    };
  }

  function computeLobbyNetPhase() {
    if (state.status === "connecting") return LOBBY_NET_CONNECTING;
    if (state.status === "error" || (state.status === "disconnected" && state.error)) {
      return LOBBY_NET_ERROR;
    }
    if (state.phase === "waiting") return LOBBY_NET_WAITING;
    if (state.phase === "countdown") return LOBBY_NET_COUNTDOWN;
    if (state.phase === "racing") return LOBBY_NET_RACING;
    if (state.phase === "results") return LOBBY_NET_RESULTS;
    return LOBBY_NET_IDLE;
  }

  function computeCountdownSec() {
    if (state.phase !== "countdown" || typeof state.countdownEndsAt !== "number") return -1;
    const serverNowEst = Date.now() + state.clockOffsetMs;
    return Math.max(0, Math.ceil((state.countdownEndsAt - serverNowEst) / 1000));
  }

  function syncLobbyToWasm() {
    if (!wasmMod || typeof wasmMod._web_lobby_sync_state !== "function") return;
    const netPhase = computeLobbyNetPhase();
    const isHost = state.myAid >= 0 && state.myAid === state.hostAid;
    const countdownSec = computeCountdownSec();
    const rttMs = typeof state.rttMs === "number" ? Math.round(state.rttMs) : -1;
    lastLobbyCountdownSec = countdownSec;

    if (netPhase === LOBBY_NET_WAITING || netPhase === LOBBY_NET_COUNTDOWN) {
      if (typeof wasmMod._web_net_clear_roster === "function") {
        wasmMod._web_net_clear_roster();
      }
      pushRosterToWasm(state.roster, { pushPeerPackets: false });
    }

    withWasmCString(wasmMod, state.roomCode || "", (codePtr) => {
      withWasmCString(wasmMod, state.error || "", (msgPtr) => {
        wasmMod._web_lobby_sync_state(
          netPhase,
          codePtr,
          state.isPrivate ? 1 : 0,
          isHost ? 1 : 0,
          state.myAid,
          state.roster.length,
          countdownSec,
          rttMs,
          msgPtr
        );
      });
    });
  }

  function syncQueueUiToWasm() {
    if (!wasmMod || typeof wasmMod._web_queue_sync_state !== "function") return;
    let phaseCode = QUI_PHASE_IDLE;
    if (state.backgroundQueue) {
      if (state.phase === "countdown" && !state.backgroundAccepted) {
        phaseCode = QUI_PHASE_MATCH_FOUND;
      } else if (state.status === "connecting") {
        phaseCode = QUI_PHASE_CONNECTING;
      } else if (state.phase === "waiting" || state.phase === "countdown") {
        phaseCode = QUI_PHASE_QUEUED;
      }
    } else if (state.missedMatch) {
      phaseCode = QUI_PHASE_MISSED;
    } else if (state.status === "error" && state.error) {
      phaseCode = QUI_PHASE_ERROR;
    }

    const qCount = state.missedMatch
      ? state.missedMatch.questionCount || 30
      : state.questionCount || 30;
    const elapsedSec =
      state.backgroundQueue && state.queueStartedAt
        ? Math.max(0, Math.floor((Date.now() - state.queueStartedAt) / 1000))
        : 0;
    const autoDeclineSec =
      state.autoDeclineAt && state.phase === "countdown"
        ? Math.max(0, Math.ceil((state.autoDeclineAt - Date.now()) / 1000))
        : 0;
    const autoDeclineTotalSec =
      state.autoDeclineTotalMs > 0
        ? Math.max(1, Math.round(state.autoDeclineTotalMs / 1000))
        : 20;
    const pCount = state.roster ? state.roster.length : 0;
    const rtt = typeof state.rttMs === "number" ? Math.round(state.rttMs) : -1;
    const msg = state.error || "";
    lastQueueSyncSec = elapsedSec * 1000 + autoDeclineSec;

    withWasmCString(wasmMod, myProfile.name || "Player", (namePtr) => {
      withWasmCString(wasmMod, msg, (msgPtr) => {
        wasmMod._web_queue_sync_state(
          phaseCode,
          qCount,
          pCount,
          elapsedSec,
          autoDeclineSec,
          autoDeclineTotalSec,
          state.matchFoundSeq || 0,
          rtt,
          namePtr,
          msgPtr
        );
      });
    });
  }

  function emit() {
    syncLobbyToWasm();
    syncQueueUiToWasm();
    const snap = getState();
    for (const fn of listeners) {
      try {
        fn(snap);
      } catch (err) {
        console.error("[BrainAgeNet] listener error:", err);
      }
    }
  }

  function clearAutoDeclineTimer() {
    if (autoDeclineTimer !== null) {
      clearTimeout(autoDeclineTimer);
      autoDeclineTimer = null;
    }
  }

  function clearTimers() {
    if (pingTimer !== null) {
      clearInterval(pingTimer);
      pingTimer = null;
    }
    if (launchTimer !== null) {
      clearTimeout(launchTimer);
      launchTimer = null;
    }
    clearAutoDeclineTimer();
  }

  function triggerMissedBackgroundMatch() {
    clearAutoDeclineTimer();
    const missed = {
      mode: state.mode || "calc30",
      questionCount: state.questionCount || 30,
      at: Date.now(),
    };
    leave({ returnToMenu: false });
    state.missedMatch = missed;
    emit();
  }

  function syncBackgroundAutoDecline() {
    clearAutoDeclineTimer();
    if (!state.backgroundQueue || state.backgroundAccepted || state.phase !== "countdown") {
      state.autoDeclineAt = null;
      state.autoDeclineTotalMs = 0;
      return;
    }
    if (typeof state.countdownEndsAt !== "number") return;

    const serverNowEst = Date.now() + state.clockOffsetMs;
    const rawRemainingMs = Math.max(0, state.countdownEndsAt - serverNowEst);
    const bufferMs = rawRemainingMs > 5000 ? 2000 : Math.min(500, Math.floor(rawRemainingMs * 0.2));
    const waitMs = Math.max(0, rawRemainingMs - bufferMs);
    const deadline = Date.now() + waitMs;

    if (!state.autoDeclineTotalMs || waitMs > state.autoDeclineTotalMs) {
      state.autoDeclineTotalMs = Math.max(1000, waitMs);
    }
    state.autoDeclineAt = deadline;

    if (waitMs <= 50) {
      triggerMissedBackgroundMatch();
      return;
    }
    autoDeclineTimer = setTimeout(() => {
      autoDeclineTimer = null;
      if (state.backgroundQueue && !state.backgroundAccepted && state.phase === "countdown") {
        triggerMissedBackgroundMatch();
      }
    }, waitMs);
  }

  function updateClockOffset(serverNow, rttMs = 0) {
    if (typeof serverNow !== "number" || !Number.isFinite(serverNow)) return;
    const estOffset = serverNow - (Date.now() - rttMs / 2);
    if (state.rttMs === null) {
      state.clockOffsetMs = estOffset;
    } else {
      state.clockOffsetMs = state.clockOffsetMs * 0.7 + estOffset * 0.3;
    }
  }

  function syncDnfGraceToWasm() {
    if (!wasmMod || !inWasmMatch) return;
    let sec = -1;
    if (state.phase === "racing" && typeof state.dnfEndsAt === "number") {
      const serverNowEst = Date.now() + state.clockOffsetMs;
      sec = Math.max(0, Math.ceil((state.dnfEndsAt - serverNowEst) / 1000));
    }
    if (sec !== lastDnfGraceSec) {
      lastDnfGraceSec = sec;
      wasmMod._web_net_set_dnf_grace(sec);
    }
  }

  function pushRosterToWasm(roster, { pushPeerPackets = false } = {}) {
    if (!wasmMod || !Array.isArray(roster)) return;
    const mask = state.activeMask || 0;
    for (const p of roster) {
      if (typeof p.aid !== "number" || p.aid < 0 || p.aid >= 16) continue;
      withWasmCString(wasmMod, p.name || `Player ${p.aid + 1}`, (ptr) => {
        wasmMod._web_net_set_roster_entry(
          p.aid,
          ptr,
          clampFavColor(p.favColor),
          1,
          p.ready ? 1 : 0,
          Number(p.solved) || 0,
          Number(p.finishFrames) || 0,
          Number(p.status) || 0
        );
      });

      if (pushPeerPackets && p.aid !== state.myAid) {
        if (p.status === STATUS_RACING) {
          wasmMod._web_net_set_peer_packet(p.aid, 3, mask, (Number(p.solved) || 0) >>> 0);
        } else {
          const ff = (Number(p.finishFrames) || SCORE_LEFT) >>> 0;
          wasmMod._web_net_set_peer_packet(p.aid, 4, mask, ff);
        }
      }
    }
  }

  function launchMatchInWasm() {
    launchTimer = null;
    if (!wasmMod || state.phase !== "racing") return;

    const me = state.roster.find((p) => p.aid === state.myAid);
    const ownerName = me ? me.name : myProfile.name;
    const ownerColor = me ? me.favColor : myProfile.favColor;

    withWasmCString(wasmMod, ownerName, (ptr) => {
      wasmMod._web_net_set_owner_info(ptr, clampFavColor(ownerColor));
    });

    const isLeft = Boolean(getIsLeftHanded && getIsLeftHanded());
    wasmMod._web_net_enter_vs_match(
      state.myAid,
      state.activeMask,
      state.matchSeed >>> 0,
      state.questionCount,
      isLeft ? 1 : 0
    );

    inWasmMatch = true;
    lastLocalSeq = wasmMod._web_net_get_local_packet_seq() >>> 0;
    lastProgressSent = -1;
    finishSent = false;
    lastDnfGraceSec = -1;

    wasmMod._web_net_set_link_level(state.linkLevel);
    pushRosterToWasm(state.roster, { pushPeerPackets: false });
    for (const p of state.roster) {
      if (p.aid !== state.myAid && p.status !== STATUS_RACING) {
        const ff = (Number(p.finishFrames) || SCORE_LEFT) >>> 0;
        wasmMod._web_net_set_peer_packet(p.aid, 4, state.activeMask, ff);
      }
    }
    syncDnfGraceToWasm();
  }

  function sendJson(obj) {
    if (!ws || ws.readyState !== WebSocket.OPEN) return false;
    try {
      ws.send(JSON.stringify(obj));
      return true;
    } catch {
      return false;
    }
  }

  function handleServerMessage(msg) {
    if (!msg || typeof msg.type !== "string") return;

    switch (msg.type) {
      case "pong": {
        const sentAt = Number(msg.t) || 0;
        const rtt = sentAt > 0 ? Math.max(0, Date.now() - sentAt) : 0;
        state.rttMs = rtt;
        updateClockOffset(msg.serverNow, rtt);
        state.linkLevel = rttToLinkLevel(rtt);
        if (wasmMod) {
          wasmMod._web_net_set_link_level(state.linkLevel);
        }
        emit();
        break;
      }

      case "room_state": {
        const prevPhase = state.phase;
        if (typeof msg.serverNow === "number") updateClockOffset(msg.serverNow, state.rttMs || 0);
        state.roomCode = msg.roomCode || state.roomCode;
        state.isPrivate = Boolean(msg.isPrivate);
        state.mode = msg.mode || state.mode;
        state.questionCount = Number(msg.questionCount) || state.questionCount;
        if (wasmMod && typeof wasmMod._web_net_set_vs_question_count === "function") {
          wasmMod._web_net_set_vs_question_count(state.questionCount);
        }
        state.phase = msg.phase || "waiting";
        state.myAid = typeof msg.myAid === "number" ? msg.myAid : state.myAid;
        state.hostAid = typeof msg.hostAid === "number" ? msg.hostAid : state.hostAid;
        state.activeMask = Number(msg.activeMask) || 0;
        state.countdownEndsAt = msg.countdownEndsAt ?? null;
        state.dnfEndsAt = msg.dnfEndsAt ?? null;
        state.roster = Array.isArray(msg.roster) ? msg.roster : [];
        if (state.phase === "waiting") {
          state.standings = [];
          state.lastFinishRejected = null;
          inWasmMatch = false;
          clearAutoDeclineTimer();
          state.autoDeclineAt = null;
          state.autoDeclineTotalMs = 0;
        } else if (state.phase === "countdown" && state.backgroundQueue && !state.backgroundAccepted) {
          if (prevPhase !== "countdown") {
            state.matchFoundSeq += 1;
            state.autoDeclineTotalMs = 0;
          }
          syncBackgroundAutoDecline();
        }
        emit();
        break;
      }

      case "match_start": {
        // Never hijack a player's single-player session if they didn't accept a background match
        if (state.backgroundQueue && !state.backgroundAccepted) {
          triggerMissedBackgroundMatch();
          return;
        }
        clearAutoDeclineTimer();
        state.backgroundQueue = false;
        state.autoDeclineAt = null;
        state.autoDeclineTotalMs = 0;
        if (typeof msg.serverNow === "number") updateClockOffset(msg.serverNow, state.rttMs || 0);
        state.roomCode = msg.roomCode || state.roomCode;
        state.mode = msg.mode || state.mode;
        state.myAid = typeof msg.myAid === "number" ? msg.myAid : state.myAid;
        state.activeMask = Number(msg.activeMask) || 0;
        state.matchSeed = (Number(msg.matchSeed) || 1) >>> 0;
        state.questionCount = Number(msg.questionCount) || 30;
        state.serverStartMs = typeof msg.serverStartMs === "number" ? msg.serverStartMs : Date.now();
        state.countdownEndsAt = null;
        state.dnfEndsAt = null;
        state.standings = [];
        state.lastFinishRejected = null;
        state.phase = "racing";
        state.roster = Array.isArray(msg.roster) ? msg.roster : [];

        if (launchTimer !== null) {
          clearTimeout(launchTimer);
          launchTimer = null;
        }
        const localNowServerEst = Date.now() + state.clockOffsetMs;
        const delayMs = Math.max(0, Math.min(3000, Math.round(state.serverStartMs - localNowServerEst)));
        if (delayMs <= 16) {
          launchMatchInWasm();
        } else {
          launchTimer = setTimeout(launchMatchInWasm, delayMs);
        }
        emit();
        break;
      }

      case "race_snapshot": {
        if (typeof msg.serverNow === "number") updateClockOffset(msg.serverNow, state.rttMs || 0);
        if (typeof msg.activeMask === "number") state.activeMask = msg.activeMask;
        state.dnfEndsAt = msg.dnfEndsAt ?? null;
        if (Array.isArray(msg.roster)) {
          state.roster = msg.roster;
          if (inWasmMatch) {
            pushRosterToWasm(state.roster, { pushPeerPackets: true });
          }
        }
        syncDnfGraceToWasm();
        emit();
        break;
      }

      case "match_over": {
        if (typeof msg.serverNow === "number") updateClockOffset(msg.serverNow, state.rttMs || 0);
        state.phase = "results";
        state.dnfEndsAt = null;
        if (Array.isArray(msg.roster)) {
          state.roster = msg.roster;
        }
        state.standings = Array.isArray(msg.standings) ? msg.standings : [];
        if (inWasmMatch) {
          pushRosterToWasm(state.roster, { pushPeerPackets: true });
          if (wasmMod) {
            wasmMod._web_net_set_dnf_grace(-1);
            lastDnfGraceSec = -1;
          }
        }
        emit();
        break;
      }

      case "finish_rejected": {
        state.lastFinishRejected = {
          reason: msg.reason || "REJECTED",
          aid: msg.aid,
        };
        emit();
        break;
      }

      case "error": {
        state.error = msg.message || msg.code || "Multiplayer error";
        emit();
        break;
      }

      default:
        break;
    }
  }

  function closeSocketOnly() {
    clearTimers();
    if (ws) {
      intentionalClose = true;
      try {
        ws.close(1000, "client leave");
      } catch {
        /* ignore */
      }
      ws = null;
    }
  }

  function openRoomSocket(wsPath, { name, favColor, mode } = {}) {
    closeSocketOnly();
    myProfile = {
      name: sanitizeClientName(name ?? myProfile.name),
      favColor: clampFavColor(favColor ?? myProfile.favColor),
    };
    state.status = "connecting";
    state.error = null;
    state.standings = [];
    state.lastFinishRejected = null;
    emit();

    const url = toWsUrl(serverUrl, wsPath, {
      name: myProfile.name,
      color: myProfile.favColor,
      mode: mode || state.mode,
      client: clientTag,
      v: PROTOCOL_VERSION,
    });

    return new Promise((resolve, reject) => {
      let settled = false;
      intentionalClose = false;
      const sock = new WebSocket(url);
      ws = sock;

      sock.addEventListener("open", () => {
        if (ws !== sock) return;
        state.status = "connected";
        state.error = null;
        updateStatusPollingSchedule();
        sendJson({
          type: "join",
          name: myProfile.name,
          favColor: myProfile.favColor,
          clientTag,
          protocolVersion: PROTOCOL_VERSION,
        });
        sendJson({ type: "ping", t: Date.now() });
        pingTimer = setInterval(() => {
          sendJson({ type: "ping", t: Date.now() });
        }, PING_INTERVAL_MS);
        emit();
        if (!settled) {
          settled = true;
          resolve(getState());
        }
      });

      sock.addEventListener("message", (ev) => {
        if (ws !== sock) return;
        let msg;
        try {
          msg = JSON.parse(String(ev.data));
        } catch {
          return;
        }
        handleServerMessage(msg);
      });

      sock.addEventListener("error", () => {
        if (ws !== sock) return;
        state.error = "Server offline -- check your connection.";
        if (!settled) {
          settled = true;
          state.status = "error";
          emit();
          reject(new Error(state.error));
        }
      });

      sock.addEventListener("close", (ev) => {
        if (ws !== sock) return;
        clearTimers();
        ws = null;
        const wasIntentional = intentionalClose;
        intentionalClose = false;

        if (!wasIntentional) {
          state.status = "disconnected";
          state.backgroundQueue = false;
          state.backgroundAccepted = false;
          state.queueStartedAt = null;
          state.autoDeclineAt = null;
          state.autoDeclineTotalMs = 0;
          state.error =
            ev.code === 4003
              ? "Client update required. Please refresh."
              : ev.reason ||
                (ev.code === 4001
                  ? "Room is full."
                  : ev.code === 4002
                  ? "Match already starting."
                  : "Server offline -- check your connection.");
          if (wasmMod && inWasmMatch && state.phase === "racing") {
            for (const p of state.roster) {
              if (p.aid !== state.myAid && p.status === STATUS_RACING) {
                p.status = STATUS_LEFT;
                p.finishFrames = SCORE_LEFT;
              }
            }
            pushRosterToWasm(state.roster, { pushPeerPackets: true });
            wasmMod._web_net_set_link_level(0);
          }
          if (!settled) {
            settled = true;
            reject(new Error(state.error));
          }
        }
        emit();
      });
    });
  }

  async function postApi(route, payload) {
    let res;
    try {
      res = await fetch(`${serverUrl}${route}`, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "X-Client-Id": clientTag,
        },
        body: JSON.stringify({
          ...(payload || {}),
          protocolVersion: PROTOCOL_VERSION,
          clientTag,
        }),
      });
    } catch {
      throw new Error("Server offline -- check your connection.");
    }
    let data = null;
    try {
      data = await res.json();
    } catch {
      /* ignore */
    }
    if (!res.ok) {
      if (res.status === 403) {
        throw new Error(data?.error || "This client is blocked from this server.");
      }
      if (res.status === 426) {
        throw new Error(data?.error || "Client update required. Please refresh.");
      }
      throw new Error(data?.error || `Server error (${res.status})`);
    }
    return data;
  }

  function recordConnectFailure(err) {
    clearAutoDeclineTimer();
    state.status = "error";
    state.phase = "idle";
    state.backgroundQueue = false;
    state.backgroundAccepted = false;
    state.queueStartedAt = null;
    state.autoDeclineAt = null;
    state.autoDeclineTotalMs = 0;
    state.error = err?.message || "Server offline -- check your connection.";
    emit();
  }

  async function checkHealth() {
    const res = await fetch(`${serverUrl}/health`, { method: "GET" });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    return res.json();
  }

  async function submitFeedback(payload) {
    let res;
    try {
      res = await fetch(`${serverUrl}/api/feedback`, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "X-Client-Id": clientTag,
        },
        body: JSON.stringify(payload || {}),
      });
    } catch {
      const err = new Error("Couldn't reach the feedback server right now.");
      err.network = true;
      throw err;
    }
    let data = null;
    try {
      data = await res.json();
    } catch {
      /* ignore */
    }
    if (!res.ok) {
      const msg =
        res.status === 403
          ? data?.error || "This client is blocked from this server."
          : res.status === 426
          ? data?.error || "Client update required. Please refresh."
          : data?.error || `Server error (${res.status})`;
      const err = new Error(msg);
      err.status = res.status;
      if (res.status >= 500) err.network = true;
      throw err;
    }
    return data || { ok: true };
  }

  function modeToQuestionCount(mode) {
    if (mode === "calc50") return 50;
    if (mode === "calc100") return 100;
    return 30;
  }

  async function joinPublic(mode = "calc30", opts = {}) {
    state.mode = mode;
    state.questionCount = modeToQuestionCount(mode);
    state.status = "connecting";
    state.error = null;
    state.missedMatch = null;
    if (!opts._keepBackground) {
      state.backgroundQueue = false;
      state.backgroundAccepted = true;
      state.queueStartedAt = null;
      state.autoDeclineAt = null;
      state.autoDeclineTotalMs = 0;
    }
    emit();
    try {
      const assigned = await postApi("/api/matchmake", { mode });
      state.roomCode = assigned.roomCode;
      state.isPrivate = false;
      state.questionCount = assigned.questionCount || modeToQuestionCount(mode);
      await openRoomSocket(assigned.wsPath, { ...opts, mode: assigned.mode });
      return { ...assigned, state: getState() };
    } catch (err) {
      recordConnectFailure(err);
      throw err;
    }
  }

  async function joinBackgroundQueue(mode = "calc30", opts = {}) {
    state.backgroundQueue = true;
    state.backgroundAccepted = false;
    state.queueStartedAt = Date.now();
    state.autoDeclineAt = null;
    state.autoDeclineTotalMs = 0;
    state.missedMatch = null;
    return joinPublic(mode, { ...opts, _keepBackground: true });
  }

  function acceptBackgroundMatch() {
    if (!state.backgroundQueue && state.phase !== "waiting" && state.phase !== "countdown") {
      return false;
    }
    clearAutoDeclineTimer();
    state.backgroundQueue = false;
    state.backgroundAccepted = true;
    state.autoDeclineAt = null;
    state.autoDeclineTotalMs = 0;
    state.missedMatch = null;
    if (wasmMod && typeof wasmMod._web_net_set_vs_question_count === "function") {
      wasmMod._web_net_set_vs_question_count(state.questionCount || 30);
    }
    if (state.phase === "countdown") {
      setReady(true);
    }
    emit();
    if (wasmMod) {
      if (state.phase === "racing") {
        launchMatchInWasm();
      } else if (typeof wasmMod._web_lobby_enter_waiting_room === "function") {
        const isLeft = Boolean(getIsLeftHanded && getIsLeftHanded());
        wasmMod._web_lobby_enter_waiting_room(isLeft ? 1 : 0);
      }
    }
    return true;
  }

  function openLobbyFromBackground() {
    if (state.phase !== "waiting" && state.phase !== "countdown") return false;
    clearAutoDeclineTimer();
    state.backgroundQueue = false;
    state.backgroundAccepted = true;
    state.autoDeclineAt = null;
    state.autoDeclineTotalMs = 0;
    if (wasmMod && typeof wasmMod._web_net_set_vs_question_count === "function") {
      wasmMod._web_net_set_vs_question_count(state.questionCount || 30);
    }
    emit();
    if (wasmMod && typeof wasmMod._web_lobby_enter_waiting_room === "function") {
      const isLeft = Boolean(getIsLeftHanded && getIsLeftHanded());
      wasmMod._web_lobby_enter_waiting_room(isLeft ? 1 : 0);
    }
    return true;
  }

  function declineBackgroundMatch() {
    leave({ returnToMenu: false });
  }

  function minimizeLobbyToBackground() {
    if (state.isPrivate || state.phase !== "waiting") return false;
    state.backgroundQueue = true;
    state.backgroundAccepted = false;
    state.queueStartedAt = state.queueStartedAt || Date.now();
    state.autoDeclineAt = null;
    state.autoDeclineTotalMs = 0;
    state.missedMatch = null;
    if (wasmMod && typeof wasmMod._web_lobby_minimize_to_title === "function") {
      wasmMod._web_lobby_minimize_to_title();
    }
    emit();
    return true;
  }

  function openPrivateFromAnywhere(action, mode = "calc30") {
    const code = action === "create" ? 1 : action === "join" ? 2 : 0;
    if (!code || !wasmMod) return false;
    if (state.backgroundQueue || state.status === "connected" || state.status === "connecting") {
      leave({ returnToMenu: false });
    }
    state.mode = mode;
    state.questionCount = modeToQuestionCount(mode);
    state.missedMatch = null;
    const isLeft = Boolean(getIsLeftHanded && getIsLeftHanded());
    if (typeof wasmMod._web_lobby_open_private_action === "function") {
      wasmMod._web_lobby_open_private_action(code, state.questionCount, isLeft ? 1 : 0);
    }
    emit();
    return true;
  }

  function setPlayerName(name) {
    const clean = sanitizeClientName(name);
    myProfile.name = clean;
    savePlayerName(clean);
    if (wasmMod) {
      if (typeof wasmMod._web_lobby_set_player_name === "function") {
        withWasmCString(wasmMod, clean, (ptr) => {
          wasmMod._web_lobby_set_player_name(ptr);
        });
      }
      if (typeof wasmMod._web_net_set_owner_info === "function") {
        withWasmCString(wasmMod, clean, (ptr) => {
          wasmMod._web_net_set_owner_info(ptr, clampFavColor(myProfile.favColor));
        });
      }
    }
    if (ws && ws.readyState === WebSocket.OPEN && (state.phase === "waiting" || state.phase === "countdown")) {
      sendJson({
        type: "join",
        name: myProfile.name,
        favColor: myProfile.favColor,
        clientTag,
        protocolVersion: PROTOCOL_VERSION,
      });
    }
    emit();
    return clean;
  }

  function clearMissedMatch() {
    if (!state.missedMatch) return;
    state.missedMatch = null;
    emit();
  }

  function playAlertSfx(sfxId = 0x27) {
    if (wasmMod && typeof wasmMod._web_lobby_play_alert_sfx === "function") {
      try {
        wasmMod._web_lobby_play_alert_sfx(sfxId);
        return true;
      } catch {
        return false;
      }
    }
    return false;
  }

  async function createPrivate(mode = "calc30", opts = {}) {
    state.mode = mode;
    state.status = "connecting";
    state.error = null;
    emit();
    try {
      const created = await postApi("/api/rooms", { mode });
      state.roomCode = created.roomCode;
      state.isPrivate = true;
      state.questionCount = created.questionCount || 30;
      await openRoomSocket(created.wsPath, { ...opts, mode: created.mode });
      return { ...created, state: getState() };
    } catch (err) {
      recordConnectFailure(err);
      throw err;
    }
  }

  async function joinPrivate(roomCode, opts = {}) {
    const code = String(roomCode || "").trim().toUpperCase();
    if (!/^[23456789ABCDEFGHJKMNPQRSTUVWXYZ]{4}$/.test(code)) {
      const err = new Error("Invalid 4-char room code.");
      recordConnectFailure(err);
      throw err;
    }
    state.roomCode = code;
    state.isPrivate = true;
    try {
      await openRoomSocket(`/ws/room/${code}`, opts);
      return { roomCode: code, state: getState() };
    } catch (err) {
      recordConnectFailure(err);
      throw err;
    }
  }

  function setReady(ready = true) {
    return sendJson({ type: "ready", ready: Boolean(ready) });
  }

  function hostStart() {
    return sendJson({ type: "host_start" });
  }

  function playAgain() {
    return sendJson({ type: "play_again" });
  }

  function leave({ returnToMenu = true } = {}) {
    closeSocketOnly();
    const wasInMatch = inWasmMatch;
    inWasmMatch = false;
    lastProgressSent = -1;
    finishSent = false;
    lastDnfGraceSec = -1;

    if (wasmMod) {
      const curScene = typeof wasmMod._web_get_current_scene === "function" ? wasmMod._web_get_current_scene() : -1;
      const inVsScene = curScene === 0x10 || curScene === 0x43 || curScene === 0x2b;
      if (returnToMenu && (wasInMatch || inVsScene)) {
        wasmMod._web_net_leave_match();
      } else {
        wasmMod._web_net_set_online_mode(0);
      }
    }

    state.status = "idle";
    state.error = null;
    state.roomCode = null;
    state.isPrivate = false;
    state.phase = "idle";
    state.myAid = -1;
    state.hostAid = -1;
    state.activeMask = 0;
    state.matchSeed = 0;
    state.countdownEndsAt = null;
    state.serverStartMs = null;
    state.dnfEndsAt = null;
    state.roster = [];
    state.standings = [];
    state.lastFinishRejected = null;
    state.backgroundQueue = false;
    state.backgroundAccepted = false;
    state.queueStartedAt = null;
    state.autoDeclineAt = null;
    state.autoDeclineTotalMs = 0;
    state.missedMatch = null;
    updateStatusPollingSchedule();
    emit();
  }

  function setServerUrl(url) {
    if (url === null || url === "") {
      try {
        localStorage.removeItem(SERVER_URL_STORAGE_KEY);
      } catch {
        /* ignore */
      }
      serverUrl = resolveInitialServerUrl();
    } else {
      const norm = normalizeHttpUrl(url);
      if (!norm) throw new Error("Server URL must start with http:// or https://");
      serverUrl = norm;
      try {
        localStorage.setItem(SERVER_URL_STORAGE_KEY, norm);
      } catch {
        /* ignore */
      }
    }
    state.serverUrl = serverUrl;
    if (lastSceneId === SCENE_WIRELESS_MENU) {
      startQueuePolling();
    }
    emit();
    return serverUrl;
  }

  function clearPendingInvite() {
    state.pendingInviteCode = null;
    inviteAutoEntered = true;
    emit();
  }

  function copyInviteLink(code) {
    const clean = String(code || state.roomCode || "").trim().toUpperCase();
    if (!clean) return;
    const shareUrl = new URL(window.location.href);
    shareUrl.searchParams.set("room", clean);
    lastCopiedUrl = shareUrl.href;
    copyTextToClipboard(lastCopiedUrl);
    if (wasmMod && typeof wasmMod._web_lobby_notify_copied === "function") {
      wasmMod._web_lobby_notify_copied();
    }
  }

  function pollLobbyActions(mod) {
    if (!mod || typeof mod._web_lobby_poll_action !== "function") return;
    for (let guard = 0; guard < 8; guard++) {
      const act = mod._web_lobby_poll_action();
      if (!act) break;
      const arg = readWasmCString(mod, mod._web_lobby_get_action_arg());
      switch (act) {
        case LOBBY_ACT_JOIN_PUBLIC:
          joinPublic(arg || "calc30", myProfile).catch(() => {});
          break;
        case LOBBY_ACT_CREATE_PRIV:
          createPrivate(arg || "calc30", myProfile).catch(() => {});
          break;
        case LOBBY_ACT_JOIN_PRIV:
          joinPrivate(arg, myProfile).catch(() => {});
          break;
        case LOBBY_ACT_SET_READY:
          setReady(arg === "1");
          break;
        case LOBBY_ACT_HOST_START:
          hostStart();
          break;
        case LOBBY_ACT_COPY_LINK:
          copyInviteLink(arg);
          break;
        case LOBBY_ACT_SET_NAME:
          myProfile.name = sanitizeClientName(arg);
          savePlayerName(myProfile.name);
          break;
        case LOBBY_ACT_PLAY_AGAIN:
          playAgain();
          break;
        case LOBBY_ACT_LEAVE:
          leave({ returnToMenu: false });
          break;
        case LOBBY_ACT_MINIMIZE_BG:
          minimizeLobbyToBackground();
          break;
        default:
          break;
      }
    }
  }

  function pollQueueActions(mod) {
    if (!mod || typeof mod._web_queue_poll_action !== "function") return;
    for (let guard = 0; guard < 8; guard++) {
      const act = mod._web_queue_poll_action();
      if (!act) break;
      const arg = readWasmCString(mod, mod._web_queue_get_action_arg());
      switch (act) {
        case QUI_ACT_QUEUE_BG:
          joinBackgroundQueue(arg || "calc30", myProfile).catch(() => {});
          break;
        case QUI_ACT_ACCEPT_MATCH:
          if (typeof onBeforeMatchJump === "function") {
            try { onBeforeMatchJump(); } catch { /* ignore */ }
          }
          acceptBackgroundMatch();
          break;
        case QUI_ACT_DECLINE_MATCH:
          declineBackgroundMatch();
          break;
        case QUI_ACT_OPEN_LOBBY:
          if (typeof onBeforeMatchJump === "function") {
            try { onBeforeMatchJump(); } catch { /* ignore */ }
          }
          openLobbyFromBackground();
          break;
        case QUI_ACT_LEAVE_QUEUE:
          leave({ returnToMenu: false });
          break;
        case QUI_ACT_CREATE_PRIV:
          if (typeof onBeforeMatchJump === "function") {
            try { onBeforeMatchJump(); } catch { /* ignore */ }
          }
          openPrivateFromAnywhere("create", arg || "calc30");
          break;
        case QUI_ACT_JOIN_CODE:
          if (typeof onBeforeMatchJump === "function") {
            try { onBeforeMatchJump(); } catch { /* ignore */ }
          }
          openPrivateFromAnywhere("join", arg || "calc30");
          break;
        case QUI_ACT_SET_NAME:
          setPlayerName(arg);
          break;
        case QUI_ACT_CLEAR_MISSED:
          clearMissedMatch();
          break;
        case QUI_ACT_REFRESH_POLL:
          pollQueueStatusOnce();
          break;
        case QUI_ACT_SET_TAB_PREF:
          setQueueTabInGame(arg !== "0");
          break;
        case QUI_ACT_SET_TAB_Y:
          setQueueTabY(Number(arg));
          break;
        default:
          break;
      }
    }
  }

  function pushQueueCountsToWasm(onlineCode, w30, w50, w100) {
    if (wasmMod && typeof wasmMod._web_net_set_queue_counts === "function") {
      wasmMod._web_net_set_queue_counts(onlineCode, w30, w50, w100);
    }
  }

  function stopQueuePolling() {
    if (queuePollTimer !== null) {
      clearInterval(queuePollTimer);
      queuePollTimer = null;
    }
    queuePollIntervalMs = 0;
    queuePollSeq++;
  }

  function applyQueueCounts(online, w30, w50, w100) {
    const prev = state.queueCounts;
    const changed =
      prev.online !== online ||
      prev.calc30 !== w30 ||
      prev.calc50 !== w50 ||
      prev.calc100 !== w100;
    state.queueCounts = { online, calc30: w30, calc50: w50, calc100: w100 };
    const code = online === true ? 1 : online === false ? 0 : -1;
    pushQueueCountsToWasm(code, w30, w50, w100);
    if (changed) emit();
  }

  async function pollQueueStatusOnce() {
    const seq = ++queuePollSeq;
    const targetUrl = `${serverUrl}/api/status`;
    try {
      const controller = typeof AbortController === "function" ? new AbortController() : null;
      const timer = controller ? setTimeout(() => controller.abort(), 3500) : null;
      let res;
      try {
        res = await fetch(targetUrl, {
          method: "GET",
          headers: { "X-Client-Id": clientTag },
          cache: "no-store",
          signal: controller ? controller.signal : undefined,
        });
      } finally {
        if (timer !== null) clearTimeout(timer);
      }
      if (seq !== queuePollSeq) return;
      if (!res || !res.ok) {
        applyQueueCounts(false, 0, 0, 0);
        return;
      }
      const data = await res.json();
      if (seq !== queuePollSeq) return;
      if (data && data.ok && data.queues) {
        const w30 = Math.max(0, Number(data.queues.calc30?.waiting) || 0);
        const w50 = Math.max(0, Number(data.queues.calc50?.waiting) || 0);
        const w100 = Math.max(0, Number(data.queues.calc100?.waiting) || 0);
        applyQueueCounts(true, w30, w50, w100);
      } else {
        applyQueueCounts(false, 0, 0, 0);
      }
    } catch {
      if (seq !== queuePollSeq) return;
      applyQueueCounts(false, 0, 0, 0);
    }
  }

  function updateStatusPollingSchedule({ immediate = false } = {}) {
    let targetMs = 0;
    if (lastSceneId === SCENE_WIRELESS_MENU || desiredBgPollMode === "fast") {
      targetMs = QUEUE_POLL_INTERVAL_MS;
    } else if (desiredBgPollMode === "idle" && state.status !== "connected" && state.status !== "connecting") {
      targetMs = BG_QUEUE_POLL_INTERVAL_MS;
    }

    if (targetMs === 0) {
      stopQueuePolling();
      return;
    }
    if (queuePollTimer !== null && queuePollIntervalMs === targetMs) {
      if (immediate) pollQueueStatusOnce();
      return;
    }
    stopQueuePolling();
    queuePollIntervalMs = targetMs;
    if (lastSceneId === SCENE_WIRELESS_MENU && state.queueCounts.online === null) {
      pushQueueCountsToWasm(-1, 0, 0, 0);
    }
    pollQueueStatusOnce();
    queuePollTimer = setInterval(() => {
      pollQueueStatusOnce();
    }, targetMs);
  }

  function startQueuePolling() {
    updateStatusPollingSchedule({ immediate: true });
  }

  function setStatusPollMode(pollMode) {
    const next = pollMode === "fast" || pollMode === "idle" ? pollMode : "off";
    const changed = next !== desiredBgPollMode;
    desiredBgPollMode = next;
    updateStatusPollingSchedule({ immediate: changed && next === "fast" });
  }

  function attachWasm(mod, leftHandedFn, beforeJumpFn) {
    stopQueuePolling();
    lastSceneId = -1;
    lastLobbySubState = -1;
    lastQueueUiOpen = 0;
    lastQueueSyncSec = -1;
    state.sceneId = -1;
    state.lobbySubState = -1;
    wasmMod = mod || null;
    getIsLeftHanded = typeof leftHandedFn === "function" ? leftHandedFn : () => false;
    onBeforeMatchJump = typeof beforeJumpFn === "function" ? beforeJumpFn : null;
    inWasmMatch = false;
    lastLocalSeq = wasmMod ? wasmMod._web_net_get_local_packet_seq() >>> 0 : 0;
    lastProgressSent = -1;
    finishSent = false;
    lastDnfGraceSec = -1;
    inviteAutoEntered = false;

    if (wasmMod && typeof wasmMod._web_lobby_set_player_name === "function") {
      withWasmCString(wasmMod, myProfile.name, (ptr) => {
        wasmMod._web_lobby_set_player_name(ptr);
      });
    }
    if (wasmMod && typeof wasmMod._web_queue_set_tab_in_game === "function") {
      wasmMod._web_queue_set_tab_in_game(queueTabInGame ? 1 : 0);
    }
    if (wasmMod && typeof wasmMod._web_queue_set_tab_y === "function") {
      wasmMod._web_queue_set_tab_y(queueTabY);
    }
    syncLobbyToWasm();
    syncQueueUiToWasm();
    if (wasmMod) {
      setStatusPollMode(typeof document !== "undefined" && document.hidden ? "off" : "idle");
    }
  }

  function detachWasm() {
    stopQueuePolling();
    lastSceneId = -1;
    lastLobbySubState = -1;
    state.sceneId = -1;
    state.lobbySubState = -1;
    wasmMod = null;
    inWasmMatch = false;
  }

  function stepFrame(mod = wasmMod) {
    if (!mod) return;

    const curScene = typeof mod._web_get_current_scene === "function" ? mod._web_get_current_scene() : -1;
    const curSub = typeof mod._web_lobby_get_substate === "function" ? mod._web_lobby_get_substate() : -1;
    if (curScene !== lastSceneId || curSub !== lastLobbySubState) {
      const prevScene = lastSceneId;
      lastSceneId = curScene;
      lastLobbySubState = curSub;
      state.sceneId = curScene;
      state.lobbySubState = curSub;
      if (curScene === SCENE_WIRELESS_MENU || prevScene === SCENE_WIRELESS_MENU) {
        updateStatusPollingSchedule({ immediate: curScene === SCENE_WIRELESS_MENU });
      }
      emit();
    }

    // 1. Auto-enter ?room=XXXX invite link once boot logos reach SCENE_TITLE
    if (
      !inviteAutoEntered &&
      state.pendingInviteCode &&
      typeof mod._web_lobby_open_invite === "function" &&
      mod._web_get_current_scene() === SCENE_TITLE
    ) {
      inviteAutoEntered = true;
      const code = state.pendingInviteCode;
      state.pendingInviteCode = null;
      withWasmCString(mod, code, (ptr) => {
        mod._web_lobby_open_invite(ptr);
      });
    }

    // 2. Drain native DS Lobby & In-Game Queue Overlay -> JS action queues
    pollLobbyActions(mod);
    pollQueueActions(mod);

    // 2b. Adjust /api/status polling cadence when in-game DS queue overlay opens/closes
    if (typeof mod._web_queue_is_open === "function") {
      const qOpen = mod._web_queue_is_open() ? 1 : 0;
      if (qOpen !== lastQueueUiOpen) {
        lastQueueUiOpen = qOpen;
        const hidden = typeof document !== "undefined" && document.hidden;
        setStatusPollMode(hidden ? "off" : qOpen ? "fast" : "idle");
      }
    }

    // 3. Keep countdown & elapsed queue timers ticking cleanly inside DS UI
    if (state.phase === "countdown") {
      const sec = computeCountdownSec();
      if (sec !== lastLobbyCountdownSec) {
        syncLobbyToWasm();
      }
    }
    if (state.backgroundQueue) {
      const elapsedSec = state.queueStartedAt
        ? Math.max(0, Math.floor((Date.now() - state.queueStartedAt) / 1000))
        : 0;
      const autoDeclineSec =
        state.autoDeclineAt && state.phase === "countdown"
          ? Math.max(0, Math.ceil((state.autoDeclineAt - Date.now()) / 1000))
          : 0;
      const key = elapsedSec * 1000 + autoDeclineSec;
      if (key !== lastQueueSyncSec) {
        syncQueueUiToWasm();
      }
    }

    // 4. Forward live WhComm race packets (progress / finish) while racing
    if (inWasmMatch && ws && ws.readyState === WebSocket.OPEN && state.phase === "racing") {
      const seq = mod._web_net_get_local_packet_seq() >>> 0;
      if (seq !== lastLocalSeq) {
        lastLocalSeq = seq;
        const cmd = mod._web_net_get_local_packet_cmd();
        const payload = mod._web_net_get_local_packet_payload() >>> 0;
        if (cmd === 3) {
          const q = payload & 0xff;
          if (q > lastProgressSent) {
            lastProgressSent = q;
            sendJson({ type: "progress", q });
          }
        } else if (cmd === 4 && !finishSent) {
          finishSent = true;
          const frames = payload & 0xffff;
          sendJson({ type: "finish", frames });
        }
      }
      syncDnfGraceToWasm();
    }
  }

  function handleKeyboardEvent(e) {
    if (!wasmMod) return false;
    const wantsLobby =
      typeof wasmMod._web_lobby_wants_keyboard === "function" &&
      Boolean(wasmMod._web_lobby_wants_keyboard());
    const wantsQueue =
      typeof wasmMod._web_queue_wants_keyboard === "function" &&
      Boolean(wasmMod._web_queue_wants_keyboard());
    if (!wantsLobby && !wantsQueue) return false;
    if (e.ctrlKey || e.metaKey || e.altKey) return false;

    let code = 0;
    if (e.key === "Backspace") code = 8;
    else if (e.key === "Enter") code = 13;
    else if (e.key === "Escape") code = 27;
    else if (e.key && e.key.length === 1) {
      const cp = e.key.charCodeAt(0);
      if (cp >= 0x20 && cp <= 0x7e) code = cp;
    }
    if (!code) return false;

    e.preventDefault();
    if (wantsQueue) {
      wasmMod._web_queue_key_input(code);
    } else {
      wasmMod._web_lobby_key_input(code);
    }
    return true;
  }

  function inspectMatch() {
    if (!wasmMod) return null;
    const count = wasmMod._web_net_get_calc_question_count();
    const problems = [];
    for (let i = 0; i < Math.min(count, 100); i++) {
      problems.push(wasmMod._web_net_get_calc_problem_encoded(i));
    }
    return {
      sceneId: wasmMod._web_get_current_scene(),
      frameCount: wasmMod._web_get_frame_count(),
      questionCount: count,
      problems,
      resultRank: wasmMod._web_net_get_vs_result_rank(),
      resultPlayerCount: wasmMod._web_net_get_vs_result_player_count(),
      scoreboardPage: wasmMod._web_net_get_scoreboard_page(),
      scoreboardTotalPages: wasmMod._web_net_get_scoreboard_total_pages(),
    };
  }

  function inspectLobby() {
    if (!wasmMod || typeof wasmMod._web_lobby_get_substate !== "function") return null;
    return {
      sceneId: wasmMod._web_get_current_scene(),
      subState: wasmMod._web_lobby_get_substate(),
      roomCode: readWasmCString(wasmMod, wasmMod._web_lobby_get_room_code()),
      wantsKeyboard: Boolean(wasmMod._web_lobby_wants_keyboard()),
      lastCopiedUrl,
    };
  }

  function inspectQueueUi() {
    if (!wasmMod || typeof wasmMod._web_queue_get_anchor !== "function") return null;
    return {
      sceneId: wasmMod._web_get_current_scene(),
      anchor: wasmMod._web_queue_get_anchor(),
      slidePhase: typeof wasmMod._web_queue_get_slide_phase === "function" ? wasmMod._web_queue_get_slide_phase() : 0,
      tabInGame: typeof wasmMod._web_queue_get_tab_in_game === "function" ? Boolean(wasmMod._web_queue_get_tab_in_game()) : true,
      tabY: typeof wasmMod._web_queue_get_tab_y === "function" ? wasmMod._web_queue_get_tab_y() : 3,
      open: Boolean(wasmMod._web_queue_is_open()),
      wantsKeyboard: Boolean(wasmMod._web_queue_wants_keyboard()),
      toggleRect: {
        x: wasmMod._web_queue_get_toggle_x(),
        y: wasmMod._web_queue_get_toggle_y(),
        w: wasmMod._web_queue_get_toggle_w(),
        h: wasmMod._web_queue_get_toggle_h(),
      },
    };
  }

  return {
    getServerUrl: () => serverUrl,
    getClientTag: () => clientTag,
    setServerUrl,
    checkHealth,
    submitFeedback,
    refreshQueueStatus: pollQueueStatusOnce,
    setStatusPollMode,
    joinPublic,
    joinBackgroundQueue,
    acceptBackgroundMatch,
    declineBackgroundMatch,
    openLobbyFromBackground,
    minimizeLobbyToBackground,
    openPrivateFromAnywhere,
    setPlayerName,
    setQueueTabInGame,
    getQueueTabInGame,
    clearMissedMatch,
    playAlertSfx,
    createPrivate,
    joinPrivate,
    setReady,
    hostStart,
    playAgain,
    leave,
    getState,
    clearPendingInvite,
    onStateChange(fn) {
      listeners.add(fn);
      return () => listeners.delete(fn);
    },
    attachWasm,
    detachWasm,
    stepFrame,
    handleKeyboardEvent,
    inspectMatch,
    inspectLobby,
    inspectQueueUi,
    // Test helpers for headless finish transmission without handwriting delay
    sendFinishForTest(frames) {
      if (finishSent) return false;
      finishSent = true;
      return sendJson({ type: "finish", frames: Math.floor(Number(frames)) });
    },
    sendProgressForTest(q) {
      return sendJson({ type: "progress", q: Math.floor(Number(q)) });
    },
  };
}
