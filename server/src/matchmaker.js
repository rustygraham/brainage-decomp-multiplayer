/**
 * MatchmakerDO — Singleton SQLite-backed Durable Object tracking open public
 * rooms per mode (calc30 / calc50 / calc100). Persists room index in Durable
 * Object storage so open public queues survive hibernation cleanly.
 */

import { DurableObject } from "cloudflare:workers";
import { MAX_PLAYERS, generateCode, jsonResponse, resolveMode } from "./protocol.js";

const STORAGE_KEY = "openRooms";
const MIN_JOIN_WINDOW_MS = 2_000;
const STALE_ROOM_MS = 10 * 60 * 1000;

export class MatchmakerDO extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.openRooms = null;
  }

  async loadRooms() {
    if (this.openRooms !== null) return this.openRooms;
    const stored = await this.ctx.storage.get(STORAGE_KEY);
    this.openRooms = stored && typeof stored === "object" ? stored : {};
    return this.openRooms;
  }

  async saveRooms() {
    await this.ctx.storage.put(STORAGE_KEY, this.openRooms || {});
  }

  getMinJoinWindowMs() {
    return String(this.env?.FAST_TIMERS || "") === "1" ? 400 : MIN_JOIN_WINDOW_MS;
  }

  isRoomJoinable(entry, now) {
    if (!entry || !entry.roomCode) return false;
    if (now - (entry.updatedAt || 0) > STALE_ROOM_MS) return false;
    if (entry.playerCount >= MAX_PLAYERS) return false;
    if (entry.state === "waiting") return true;
    if (entry.state === "countdown") {
      if (!entry.countdownEndsAt) return true;
      return entry.countdownEndsAt - now > this.getMinJoinWindowMs();
    }
    return false;
  }

  async getStatus() {
    const rooms = await this.loadRooms();
    const now = Date.now();
    const waitingFor = (modeId) => {
      const entry = rooms[modeId];
      if (!this.isRoomJoinable(entry, now)) return 0;
      const n = Number(entry.playerCount) || 0;
      return n > 0 ? n : 0;
    };
    return {
      ok: true,
      queues: {
        calc30: { waiting: waitingFor("calc30") },
        calc50: { waiting: waitingFor("calc50") },
        calc100: { waiting: waitingFor("calc100") },
      },
    };
  }

  async assign(rawMode) {
    const mode = resolveMode(rawMode);
    if (!mode) {
      return { error: "Unsupported mode" };
    }
    const rooms = await this.loadRooms();
    const now = Date.now();
    const existing = rooms[mode.id];

    if (this.isRoomJoinable(existing, now)) {
      return {
        roomCode: existing.roomCode,
        mode: mode.id,
        questionCount: mode.questionCount,
        created: false,
      };
    }

    const roomCode = `PUB-${generateCode(4)}`;
    rooms[mode.id] = {
      roomCode,
      state: "waiting",
      playerCount: 0,
      countdownEndsAt: null,
      updatedAt: now,
    };
    await this.saveRooms();

    return {
      roomCode,
      mode: mode.id,
      questionCount: mode.questionCount,
      created: true,
    };
  }

  async report(rawMode, roomCode, state, playerCount, countdownEndsAt = null) {
    const mode = resolveMode(rawMode);
    if (!mode || !roomCode) return { ok: false };
    const rooms = await this.loadRooms();
    const current = rooms[mode.id];
    const now = Date.now();

    const joinable =
      playerCount > 0 &&
      playerCount < MAX_PLAYERS &&
      (state === "waiting" ||
        (state === "countdown" && (!countdownEndsAt || countdownEndsAt - now > this.getMinJoinWindowMs())));

    if (!current || current.roomCode === roomCode) {
      if (!joinable) {
        if (current && current.roomCode === roomCode) {
          delete rooms[mode.id];
          await this.saveRooms();
        }
      } else {
        rooms[mode.id] = {
          roomCode,
          state,
          playerCount,
          countdownEndsAt,
          updatedAt: now,
        };
        await this.saveRooms();
      }
    }
    return { ok: true };
  }

  async fetch(request) {
    const url = new URL(request.url);
    if (request.method === "GET" && url.pathname === "/internal/status") {
      const status = await this.getStatus();
      return jsonResponse(status, 200);
    }

    if (request.method === "POST" && url.pathname === "/internal/assign") {
      let body = {};
      try {
        body = await request.json();
      } catch {
        /* default */
      }
      const res = await this.assign(body.mode);
      if (res.error) return jsonResponse(res, 400);
      return jsonResponse(res, 200);
    }

    if (request.method === "POST" && url.pathname === "/internal/report") {
      let body = {};
      try {
        body = await request.json();
      } catch {
        return jsonResponse({ ok: false }, 400);
      }
      const res = await this.report(
        body.mode,
        body.roomCode,
        body.state,
        Number(body.playerCount) || 0,
        body.countdownEndsAt ?? null
      );
      return jsonResponse(res, 200);
    }

    return jsonResponse({ error: "Not found" }, 404);
  }
}
