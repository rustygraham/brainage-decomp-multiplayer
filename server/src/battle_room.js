/**
 * BattleRoomDO — Authoritative 16-player Calculation Battle Durable Object
 * using the WebSocket Hibernation API + SQLite-backed DO storage + alarms.
 * Zero setInterval / setTimeout loops so rooms hibernate cleanly when idle.
 */

import { DurableObject } from "cloudflare:workers";
import {
  DS_FPS,
  MAX_PLAYERS,
  MAX_VALID_FRAMES,
  PROTOCOL_VERSION,
  SCORE_DNF,
  SCORE_LEFT,
  STATUS_DNF,
  STATUS_FINISHED,
  STATUS_LEFT,
  STATUS_RACING,
  clampFavColor,
  computeStandings,
  extractOriginHost,
  generateMatchSeed,
  jsonResponse,
  resolveMode,
  sanitizeClientTag,
  sanitizeName,
} from "./protocol.js";

const ROOM_KEY = "room";

export class BattleRoomDO extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.room = null;
    this.lastSnapshotBroadcastMs = 0;
  }

  getTimers() {
    const fast = String(this.env?.FAST_TIMERS || "") === "1";
    return fast
      ? {
          publicCountdownMs: 2_500,
          fullAccelMs: 500,
          readyAccelMs: 500,
          privateLaunchMs: 500,
          startBufferMs: 350,
          dnfGraceMs: 1_500,
          minJoinWindowMs: 400,
          minSolveMsPerQ: 8, // ~240ms for 30q in fast test mode
          snapshotThrottleMs: 150,
        }
      : {
          publicCountdownMs: 25_000,
          fullAccelMs: 3_000,
          readyAccelMs: 5_000,
          privateLaunchMs: 3_000,
          startBufferMs: 1_000,
          dnfGraceMs: 25_000,
          minJoinWindowMs: 2_000,
          minSolveMsPerQ: 120, // 3.6s for 30q, 6s for 50q, 12s for 100q
          snapshotThrottleMs: 200,
        };
  }

  createEmptyRoom(roomCode, isPrivate, modeObj) {
    return {
      roomCode,
      isPrivate: Boolean(isPrivate),
      mode: modeObj.id,
      questionCount: modeObj.questionCount,
      hardCapMs: modeObj.hardCapMs,
      phase: "waiting", // "waiting" | "countdown" | "racing" | "results"
      hostAid: -1,
      matchSeed: 0,
      activeMask: 0,
      countdownEndsAt: null,
      serverStartMs: null,
      raceStartedAt: null,
      dnfEndsAt: null,
      hardCapAt: null,
      players: Array.from({ length: MAX_PLAYERS }, () => null),
    };
  }

  async loadRoom(fallbackCode = null, fallbackPrivate = false, fallbackMode = "calc30") {
    if (this.room) return this.room;
    const stored = await this.ctx.storage.get(ROOM_KEY);
    if (stored) {
      this.room = stored;
      this.reconcileSockets();
      return this.room;
    }
    if (fallbackCode) {
      const m = resolveMode(fallbackMode) || resolveMode("calc30");
      this.room = this.createEmptyRoom(fallbackCode, fallbackPrivate, m);
      return this.room;
    }
    return null;
  }

  async saveRoom() {
    if (!this.room) return;
    await this.ctx.storage.put(ROOM_KEY, this.room);
  }

  getSocketMap(excludeWs = null) {
    const map = new Map();
    for (const ws of this.ctx.getWebSockets()) {
      if (ws === excludeWs) continue;
      const att = ws.deserializeAttachment();
      if (att && typeof att.aid === "number") {
        map.set(att.aid, ws);
      }
    }
    return map;
  }

  reconcileSockets() {
    if (!this.room) return;
    const sockets = this.getSocketMap();
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      const p = this.room.players[aid];
      if (!p) continue;
      if (!sockets.has(aid)) {
        if (this.room.phase === "waiting" || this.room.phase === "countdown") {
          this.room.players[aid] = null;
        } else if (this.room.phase === "racing" && p.status === STATUS_RACING) {
          p.status = STATUS_LEFT;
          p.finishFrames = SCORE_LEFT;
        }
      }
    }
  }

  countConnectedPlayers(excludeWs = null) {
    if (!this.room) return 0;
    const sockets = this.getSocketMap(excludeWs);
    let count = 0;
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      if (this.room.players[aid] && sockets.has(aid)) {
        count++;
      }
    }
    return count;
  }

  firstConnectedAid(excludeWs = null) {
    const sockets = this.getSocketMap(excludeWs);
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      if (this.room.players[aid] && sockets.has(aid)) return aid;
    }
    return -1;
  }

  allocateAid() {
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      if (!this.room.players[aid]) return aid;
    }
    return -1;
  }

  buildRosterWire() {
    const out = [];
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      const p = this.room.players[aid];
      if (!p || !p.present) continue;
      out.push({
        aid,
        name: p.name,
        favColor: p.favColor,
        ready: Boolean(p.ready),
        solved: p.solved,
        finishFrames: p.finishFrames,
        status: p.status,
      });
    }
    return out;
  }

  sendTo(ws, obj) {
    try {
      ws.send(JSON.stringify(obj));
    } catch {
      /* socket closing */
    }
  }

  broadcast(obj) {
    const raw = JSON.stringify(obj);
    for (const ws of this.ctx.getWebSockets()) {
      try {
        ws.send(raw);
      } catch {
        /* ignore stale socket */
      }
    }
  }

  broadcastRoomState() {
    if (!this.room) return;
    const roster = this.buildRosterWire();
    const now = Date.now();
    for (const ws of this.ctx.getWebSockets()) {
      const att = ws.deserializeAttachment();
      if (!att) continue;
      this.sendTo(ws, {
        type: "room_state",
        roomCode: this.room.roomCode,
        isPrivate: this.room.isPrivate,
        mode: this.room.mode,
        questionCount: this.room.questionCount,
        phase: this.room.phase,
        myAid: att.aid,
        hostAid: this.room.hostAid,
        activeMask: this.room.activeMask,
        countdownEndsAt: this.room.countdownEndsAt,
        dnfEndsAt: this.room.dnfEndsAt,
        serverNow: now,
        roster,
      });
    }
  }

  broadcastRaceSnapshot(force = false) {
    if (!this.room) return;
    const now = Date.now();
    const timers = this.getTimers();
    if (!force && now - this.lastSnapshotBroadcastMs < timers.snapshotThrottleMs) {
      return;
    }
    this.lastSnapshotBroadcastMs = now;
    this.broadcast({
      type: "race_snapshot",
      roomCode: this.room.roomCode,
      phase: this.room.phase,
      activeMask: this.room.activeMask,
      dnfEndsAt: this.room.dnfEndsAt,
      serverNow: now,
      roster: this.buildRosterWire(),
    });
  }

  async reportToMatchmaker(excludeWs = null) {
    if (!this.room || this.room.isPrivate) return;
    try {
      const id = this.env.MATCHMAKER.idFromName("global-v1");
      const stub = this.env.MATCHMAKER.get(id);
      await stub.fetch("https://matchmaker.internal/internal/report", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          mode: this.room.mode,
          roomCode: this.room.roomCode,
          state: this.room.phase,
          playerCount: this.countConnectedPlayers(excludeWs),
          countdownEndsAt: this.room.countdownEndsAt,
        }),
      });
    } catch {
      /* non-fatal */
    }
  }

  async scheduleNextAlarm() {
    if (!this.room) {
      await this.ctx.storage.deleteAlarm();
      return;
    }
    let nextAt = null;
    if (this.room.phase === "countdown" && this.room.countdownEndsAt) {
      nextAt = this.room.countdownEndsAt;
    } else if (this.room.phase === "racing") {
      if (this.room.dnfEndsAt && this.room.hardCapAt) {
        nextAt = Math.min(this.room.dnfEndsAt, this.room.hardCapAt);
      } else {
        nextAt = this.room.dnfEndsAt || this.room.hardCapAt;
      }
    }
    if (nextAt) {
      await this.ctx.storage.setAlarm(nextAt);
    } else {
      await this.ctx.storage.deleteAlarm();
    }
  }

  async updateLobbyCountdown(excludeWs = null) {
    if (!this.room) return;
    if (this.room.phase !== "waiting" && this.room.phase !== "countdown") return;

    const timers = this.getTimers();
    const now = Date.now();
    const connected = this.countConnectedPlayers(excludeWs);
    const sockets = this.getSocketMap(excludeWs);

    let allReady = connected >= 2;
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      const p = this.room.players[aid];
      if (p && sockets.has(aid) && !p.ready) {
        allReady = false;
        break;
      }
    }

    if (connected < 2) {
      this.room.phase = "waiting";
      this.room.countdownEndsAt = null;
    } else if (!this.room.isPrivate) {
      // Public room dynamic countdown
      if (this.room.phase === "waiting" || !this.room.countdownEndsAt) {
        this.room.phase = "countdown";
        this.room.countdownEndsAt = now + timers.publicCountdownMs;
      }
      if (connected >= MAX_PLAYERS) {
        this.room.countdownEndsAt = Math.min(this.room.countdownEndsAt, now + timers.fullAccelMs);
      } else if (allReady) {
        this.room.countdownEndsAt = Math.min(this.room.countdownEndsAt, now + timers.readyAccelMs);
      }
    } else {
      // Private room: auto-launch when >= 2 players are all ready
      if (allReady && this.room.phase === "waiting") {
        this.room.phase = "countdown";
        this.room.countdownEndsAt = now + timers.privateLaunchMs;
      }
    }

    await this.scheduleNextAlarm();
    await this.saveRoom();
    await this.reportToMatchmaker(excludeWs);
  }

  async startMatch() {
    if (!this.room) return;
    const timers = this.getTimers();
    const now = Date.now();
    const sockets = this.getSocketMap();

    let mask = 0;
    let count = 0;
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      const p = this.room.players[aid];
      if (p && sockets.has(aid)) {
        p.present = true;
        p.ready = true;
        p.solved = 0;
        p.finishFrames = 0;
        p.status = STATUS_RACING;
        mask |= 1 << aid;
        count++;
      } else {
        this.room.players[aid] = null;
      }
    }

    if (count < 2) {
      this.room.phase = "waiting";
      this.room.countdownEndsAt = null;
      await this.scheduleNextAlarm();
      await this.saveRoom();
      await this.reportToMatchmaker();
      this.broadcastRoomState();
      return;
    }

    this.room.phase = "racing";
    this.room.matchSeed = generateMatchSeed();
    this.room.activeMask = mask;
    this.room.countdownEndsAt = null;
    this.room.serverStartMs = now + timers.startBufferMs;
    this.room.raceStartedAt = this.room.serverStartMs + 3_000; // 3s SCENE_COUNTDOWN
    this.room.dnfEndsAt = null;
    this.room.hardCapAt = this.room.raceStartedAt + this.room.hardCapMs;
    this.lastSnapshotBroadcastMs = 0;

    await this.scheduleNextAlarm();
    await this.saveRoom();
    await this.reportToMatchmaker();

    const roster = this.buildRosterWire();
    for (const [aid, ws] of sockets.entries()) {
      this.sendTo(ws, {
        type: "match_start",
        roomCode: this.room.roomCode,
        mode: this.room.mode,
        myAid: aid,
        activeMask: this.room.activeMask,
        matchSeed: this.room.matchSeed,
        questionCount: this.room.questionCount,
        serverStartMs: this.room.serverStartMs,
        serverNow: now,
        roster,
      });
    }
  }

  areAllActiveResolved() {
    if (!this.room) return true;
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      if ((this.room.activeMask & (1 << aid)) === 0) continue;
      const p = this.room.players[aid];
      if (p && p.status === STATUS_RACING) return false;
    }
    return true;
  }

  async finalizeMatch() {
    if (!this.room || this.room.phase !== "racing") return;
    const now = Date.now();
    for (let aid = 0; aid < MAX_PLAYERS; aid++) {
      if ((this.room.activeMask & (1 << aid)) === 0) continue;
      const p = this.room.players[aid];
      if (p && p.status === STATUS_RACING) {
        p.status = STATUS_DNF;
        p.finishFrames = SCORE_DNF;
      }
    }
    this.room.phase = "results";
    this.room.dnfEndsAt = null;
    this.room.hardCapAt = null;
    await this.scheduleNextAlarm();
    await this.saveRoom();
    await this.reportToMatchmaker();

    const standings = computeStandings(this.room.players);
    this.broadcast({
      type: "match_over",
      roomCode: this.room.roomCode,
      activeMask: this.room.activeMask,
      serverNow: now,
      roster: this.buildRosterWire(),
      standings,
    });
  }

  async alarm() {
    await this.loadRoom();
    if (!this.room) return;
    const now = Date.now();

    if (this.room.phase === "countdown") {
      if (this.room.countdownEndsAt && now + 50 >= this.room.countdownEndsAt) {
        await this.startMatch();
      } else {
        await this.scheduleNextAlarm();
      }
      return;
    }

    if (this.room.phase === "racing") {
      const dnfDue = this.room.dnfEndsAt && now + 50 >= this.room.dnfEndsAt;
      const capDue = this.room.hardCapAt && now + 50 >= this.room.hardCapAt;
      if (dnfDue || capDue || this.areAllActiveResolved()) {
        await this.finalizeMatch();
      } else {
        await this.scheduleNextAlarm();
      }
    }
  }

  async fetch(request) {
    const url = new URL(request.url);

    // Internal room initialization from Worker entry (/api/rooms or /api/matchmake)
    if (request.method === "POST" && url.pathname === "/internal/init") {
      let body = {};
      try {
        body = await request.json();
      } catch {
        return jsonResponse({ error: "Invalid JSON" }, 400);
      }
      const mode = resolveMode(body.mode) || resolveMode("calc30");
      const existing = await this.loadRoom();
      if (!existing) {
        this.room = this.createEmptyRoom(body.roomCode, Boolean(body.isPrivate), mode);
        await this.saveRoom();
      }
      return jsonResponse({
        ok: true,
        roomCode: this.room.roomCode,
        mode: this.room.mode,
        questionCount: this.room.questionCount,
        phase: this.room.phase,
      });
    }

    // WebSocket upgrade
    if (request.headers.get("Upgrade")?.toLowerCase() !== "websocket") {
      return jsonResponse({ error: "Expected WebSocket upgrade" }, 426);
    }

    const codeFromUrl = url.pathname.split("/").pop() || "";
    const inferredPrivate = !codeFromUrl.startsWith("PUB-");
    const modeParam = url.searchParams.get("mode") || "calc30";
    await this.loadRoom(codeFromUrl, inferredPrivate, modeParam);

    const timers = this.getTimers();
    const now = Date.now();
    const pair = new WebSocketPair();
    const [client, server] = Object.values(pair);

    // Validate join eligibility before allocating slot
    const locked =
      (this.room.phase !== "waiting" && this.room.phase !== "countdown") ||
      (this.room.phase === "countdown" &&
        this.room.countdownEndsAt &&
        this.room.countdownEndsAt - now < timers.minJoinWindowMs);

    if (locked) {
      this.ctx.acceptWebSocket(server);
      server.close(4002, "Match starting");
      return new Response(null, { status: 101, webSocket: client });
    }

    const aid = this.allocateAid();
    if (aid < 0) {
      this.ctx.acceptWebSocket(server);
      server.close(4001, "Room full");
      return new Response(null, { status: 101, webSocket: client });
    }

    const name = sanitizeName(url.searchParams.get("name"));
    const favColor = clampFavColor(url.searchParams.get("color"));
    const originHost = (request.headers.get("X-Origin-Host") || extractOriginHost(request) || "")
      .trim()
      .toLowerCase()
      .slice(0, 120);
    const clientTag = sanitizeClientTag(
      request.headers.get("X-Client-Id") || url.searchParams.get("client")
    );

    this.room.players[aid] = {
      aid,
      name,
      favColor,
      present: true,
      ready: false,
      solved: 0,
      finishFrames: 0,
      status: STATUS_RACING,
    };
    if (this.room.hostAid < 0 || !this.room.players[this.room.hostAid]) {
      this.room.hostAid = aid;
    }

    this.ctx.acceptWebSocket(server);
    server.serializeAttachment({ aid, originHost, clientTag });

    await this.updateLobbyCountdown();
    this.broadcastRoomState();

    return new Response(null, { status: 101, webSocket: client });
  }

  async webSocketMessage(ws, rawMessage) {
    await this.loadRoom();
    if (!this.room) return;

    const att = ws.deserializeAttachment();
    if (!att || typeof att.aid !== "number") return;
    const aid = att.aid;

    let msg;
    try {
      msg = JSON.parse(typeof rawMessage === "string" ? rawMessage : new TextDecoder().decode(rawMessage));
    } catch {
      return;
    }
    if (!msg || typeof msg.type !== "string") return;

    // Ping/pong works in every phase with minimal overhead
    if (msg.type === "ping") {
      this.sendTo(ws, { type: "pong", t: Number(msg.t) || 0, serverNow: Date.now() });
      return;
    }

    const player = this.room.players[aid];
    if (!player) return;

    switch (msg.type) {
      case "join": {
        if (
          msg.protocolVersion !== undefined &&
          msg.protocolVersion !== null &&
          msg.protocolVersion !== "" &&
          Number(msg.protocolVersion) !== PROTOCOL_VERSION
        ) {
          try {
            ws.close(4003, "Incompatible client version");
          } catch {
            /* socket closing */
          }
          await this.handleDisconnect(ws);
          return;
        }
        if (msg.clientTag !== undefined) {
          ws.serializeAttachment({
            aid,
            originHost: typeof att.originHost === "string" ? att.originHost : "",
            clientTag: sanitizeClientTag(msg.clientTag),
          });
        }
        if (this.room.phase === "waiting" || this.room.phase === "countdown") {
          if (msg.name !== undefined) player.name = sanitizeName(msg.name);
          if (msg.favColor !== undefined) player.favColor = clampFavColor(msg.favColor);
          await this.saveRoom();
          this.broadcastRoomState();
        }
        break;
      }

      case "ready": {
        if (this.room.phase === "waiting" || this.room.phase === "countdown") {
          player.ready = Boolean(msg.ready);
          await this.updateLobbyCountdown();
          this.broadcastRoomState();
        }
        break;
      }

      case "host_start": {
        if (!this.room.isPrivate) {
          this.sendTo(ws, { type: "error", code: "NOT_PRIVATE", message: "Only private rooms support host start" });
          return;
        }
        if (aid !== this.room.hostAid) {
          this.sendTo(ws, { type: "error", code: "NOT_HOST", message: "Only the room host can start the match" });
          return;
        }
        if (this.room.phase !== "waiting") return;
        if (this.countConnectedPlayers() < 2) {
          this.sendTo(ws, { type: "error", code: "NEED_PLAYERS", message: "At least 2 players required" });
          return;
        }
        const timers = this.getTimers();
        this.room.phase = "countdown";
        this.room.countdownEndsAt = Date.now() + timers.privateLaunchMs;
        await this.scheduleNextAlarm();
        await this.saveRoom();
        this.broadcastRoomState();
        break;
      }

      case "progress": {
        if (this.room.phase !== "racing" || player.status !== STATUS_RACING) return;
        const q = Math.floor(Number(msg.q));
        if (!Number.isFinite(q)) return;
        const clamped = Math.max(0, Math.min(this.room.questionCount, q));
        if (clamped > player.solved) {
          player.solved = clamped;
          await this.saveRoom();
          this.broadcastRaceSnapshot(false);
        }
        break;
      }

      case "finish": {
        if (this.room.phase !== "racing" || player.status !== STATUS_RACING) return;
        const timers = this.getTimers();
        const now = Date.now();
        const claimedFrames = Math.floor(Number(msg.frames));
        const minFrames = this.room.questionCount * 8;
        const elapsedSinceRaceMs = now - (this.room.raceStartedAt || this.room.serverStartMs || now);
        const elapsedSinceStartMs = now - (this.room.serverStartMs || now);
        const minWallMs = this.room.questionCount * timers.minSolveMsPerQ;

        // Server-authoritative anti-cheat sanity check
        const impossibleClaim =
          !Number.isFinite(claimedFrames) ||
          claimedFrames < minFrames ||
          claimedFrames > MAX_VALID_FRAMES ||
          elapsedSinceStartMs < minWallMs;

        if (impossibleClaim) {
          const originHost = typeof att.originHost === "string" ? att.originHost : "";
          const clientTag = sanitizeClientTag(att.clientTag);
          console.warn(
            JSON.stringify({
              event: "finish_rejected",
              reason: "IMPOSSIBLE_TIME",
              roomCode: this.room.roomCode,
              mode: this.room.mode,
              aid,
              name: player.name,
              originHost,
              clientTag,
              claimedFrames,
              serverElapsedMs: elapsedSinceStartMs,
            })
          );
          player.status = STATUS_DNF;
          player.finishFrames = SCORE_DNF;
          this.sendTo(ws, {
            type: "finish_rejected",
            reason: "IMPOSSIBLE_TIME",
            aid,
          });
        } else {
          // Cross-check against server wall clock (allow small jitter; clamp upward if clock-skewed fast)
          const serverFrames =
            elapsedSinceRaceMs > 0 ? Math.round((elapsedSinceRaceMs / 1000) * DS_FPS) : claimedFrames;
          const authoritativeFrames = Math.min(
            MAX_VALID_FRAMES,
            Math.max(minFrames, claimedFrames, Math.max(0, serverFrames - 90))
          );
          player.status = STATUS_FINISHED;
          player.solved = this.room.questionCount;
          player.finishFrames = authoritativeFrames;

          // First valid finisher triggers DNF grace countdown for remaining racers
          if (!this.room.dnfEndsAt && !this.areAllActiveResolved()) {
            this.room.dnfEndsAt = now + timers.dnfGraceMs;
            await this.scheduleNextAlarm();
          }
        }

        await this.saveRoom();
        if (this.areAllActiveResolved()) {
          await this.finalizeMatch();
        } else {
          this.broadcastRaceSnapshot(true);
        }
        break;
      }

      case "play_again": {
        if (this.room.phase !== "results") return;
        // Transition room cleanly back to lobby, compacting out LEFT slots
        const sockets = this.getSocketMap();
        for (let i = 0; i < MAX_PLAYERS; i++) {
          const p = this.room.players[i];
          if (!p || !sockets.has(i)) {
            this.room.players[i] = null;
          } else {
            p.present = true;
            p.ready = i === aid;
            p.solved = 0;
            p.finishFrames = 0;
            p.status = STATUS_RACING;
          }
        }
        this.room.phase = "waiting";
        this.room.activeMask = 0;
        this.room.matchSeed = 0;
        this.room.countdownEndsAt = null;
        this.room.serverStartMs = null;
        this.room.raceStartedAt = null;
        this.room.dnfEndsAt = null;
        this.room.hardCapAt = null;
        if (this.room.hostAid < 0 || !this.room.players[this.room.hostAid]) {
          this.room.hostAid = this.firstConnectedAid();
        }
        await this.updateLobbyCountdown();
        this.broadcastRoomState();
        break;
      }

      default:
        break;
    }
  }

  async handleDisconnect(ws) {
    await this.loadRoom();
    if (!this.room) return;

    const att = ws.deserializeAttachment();
    const aid = att && typeof att.aid === "number" ? att.aid : -1;

    if (aid >= 0 && aid < MAX_PLAYERS && this.room.players[aid]) {
      if (this.room.phase === "waiting" || this.room.phase === "countdown") {
        this.room.players[aid] = null;
        if (this.room.hostAid === aid) {
          this.room.hostAid = this.firstConnectedAid(ws);
        }
      } else if (this.room.phase === "racing") {
        const p = this.room.players[aid];
        if (p.status === STATUS_RACING) {
          p.status = STATUS_LEFT;
          p.finishFrames = SCORE_LEFT;
        }
      } else if (this.room.phase === "results") {
        if (this.room.hostAid === aid) {
          this.room.hostAid = this.firstConnectedAid(ws);
        }
      }
    }

    // Check remaining live sockets (excluding the closing socket)
    const remainingSockets = this.ctx.getWebSockets().filter((s) => s !== ws);
    if (remainingSockets.length === 0) {
      const wasPublic = !this.room.isPrivate;
      const mode = this.room.mode;
      const roomCode = this.room.roomCode;
      this.room = null;
      await this.ctx.storage.deleteAlarm();
      await this.ctx.storage.deleteAll();
      if (wasPublic) {
        try {
          const id = this.env.MATCHMAKER.idFromName("global-v1");
          const stub = this.env.MATCHMAKER.get(id);
          await stub.fetch("https://matchmaker.internal/internal/report", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ mode, roomCode, state: "empty", playerCount: 0 }),
          });
        } catch {
          /* ignore */
        }
      }
      return;
    }

    if (this.room.phase === "waiting" || this.room.phase === "countdown") {
      await this.updateLobbyCountdown(ws);
      this.broadcastRoomState();
    } else if (this.room.phase === "racing") {
      await this.saveRoom();
      if (this.areAllActiveResolved()) {
        await this.finalizeMatch();
      } else {
        this.broadcastRaceSnapshot(true);
      }
    } else {
      await this.saveRoom();
      this.broadcastRoomState();
    }
  }

  async webSocketClose(ws) {
    await this.handleDisconnect(ws);
  }

  async webSocketError(ws) {
    await this.handleDisconnect(ws);
  }
}
