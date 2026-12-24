/**
 * FeedbackDO — Singleton SQLite-backed Durable Object storing player feedback
 * reports with automatic pruning (max 500 rows) and per-IP hourly rate limits.
 */

import { DurableObject } from "cloudflare:workers";
import { generateCode, jsonResponse, sanitizeClientTag } from "./protocol.js";

const MAX_STORED_ROWS = 500;
const RATE_LIMIT_MAX_PER_HOUR = 5;
const RATE_LIMIT_WINDOW_MS = 60 * 60 * 1000;

export class FeedbackDO extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.schemaReady = false;
  }

  ensureSchema() {
    if (this.schemaReady) return;
    const sql = this.ctx.storage.sql;
    sql.exec(`
      CREATE TABLE IF NOT EXISTS feedback (
        id TEXT PRIMARY KEY,
        created_at INTEGER NOT NULL,
        category TEXT NOT NULL,
        message TEXT NOT NULL,
        contact TEXT NOT NULL,
        app_info_json TEXT NOT NULL
      );
      CREATE INDEX IF NOT EXISTS idx_feedback_created ON feedback(created_at DESC);
      CREATE TABLE IF NOT EXISTS rate_limits (
        ip_key TEXT NOT NULL,
        ts INTEGER NOT NULL
      );
      CREATE INDEX IF NOT EXISTS idx_rate_limits_ip_ts ON rate_limits(ip_key, ts);
    `);
    this.schemaReady = true;
  }

  getRateLimitMax() {
    const raw = Number(this.env?.FEEDBACK_RATE_LIMIT_MAX);
    if (Number.isFinite(raw) && raw >= 1 && raw <= 100) {
      return Math.floor(raw);
    }
    return RATE_LIMIT_MAX_PER_HOUR;
  }

  submitEntry({ ipKey, category, message, contact, appInfo, originHost, clientTag }) {
    this.ensureSchema();
    const sql = this.ctx.storage.sql;
    const now = Date.now();
    const cutoff = now - RATE_LIMIT_WINDOW_MS;
    const key = String(ipKey || "unknown").slice(0, 64);

    // Clean expired rate-limit entries and check per-IP hourly quota
    sql.exec("DELETE FROM rate_limits WHERE ts < ?", cutoff);
    const countRow = sql
      .exec("SELECT COUNT(*) AS cnt FROM rate_limits WHERE ip_key = ? AND ts >= ?", key, cutoff)
      .one();
    const recentCount = Number(countRow?.cnt || 0);
    if (recentCount >= this.getRateLimitMax()) {
      return {
        rateLimited: true,
        retryAfterSec: 3600,
      };
    }

    const id = `fb_${now.toString(36)}_${generateCode(6).toLowerCase()}`;
    const normalizedAppInfo =
      appInfo && typeof appInfo === "object" && !Array.isArray(appInfo) ? { ...appInfo } : {};
    if (!normalizedAppInfo.originHost && typeof originHost === "string" && originHost.trim()) {
      normalizedAppInfo.originHost = originHost.trim().toLowerCase().slice(0, 80);
    }
    if (!normalizedAppInfo.clientTag) {
      normalizedAppInfo.clientTag = sanitizeClientTag(clientTag);
    }
    const appInfoJson = JSON.stringify(normalizedAppInfo);

    sql.exec("INSERT INTO rate_limits (ip_key, ts) VALUES (?, ?)", key, now);
    sql.exec(
      "INSERT INTO feedback (id, created_at, category, message, contact, app_info_json) VALUES (?, ?, ?, ?, ?, ?)",
      id,
      now,
      category,
      message,
      contact,
      appInfoJson
    );

    // Keep storage compact by pruning oldest rows beyond MAX_STORED_ROWS
    sql.exec(
      `DELETE FROM feedback
       WHERE id NOT IN (
         SELECT id FROM feedback ORDER BY created_at DESC LIMIT ?
       )`,
      MAX_STORED_ROWS
    );

    return {
      ok: true,
      id,
      createdAt: now,
    };
  }

  listEntries(limit = 50) {
    this.ensureSchema();
    const clamped = Math.max(1, Math.min(200, Math.floor(Number(limit) || 50)));
    const rows = this.ctx.storage.sql
      .exec(
        "SELECT id, created_at, category, message, contact, app_info_json FROM feedback ORDER BY created_at DESC LIMIT ?",
        clamped
      )
      .toArray();

    const items = rows.map((r) => {
      let appInfo = {};
      try {
        appInfo = JSON.parse(String(r.app_info_json || "{}"));
      } catch {
        appInfo = {};
      }
      return {
        id: String(r.id),
        createdAt: Number(r.created_at),
        category: String(r.category),
        message: String(r.message),
        contact: String(r.contact || ""),
        appInfo,
      };
    });

    return {
      ok: true,
      count: items.length,
      items,
    };
  }

  async fetch(request) {
    const url = new URL(request.url);

    if (request.method === "POST" && url.pathname === "/internal/submit") {
      let body;
      try {
        body = await request.json();
      } catch {
        return jsonResponse({ error: "Invalid JSON" }, 400);
      }
      const result = this.submitEntry(body || {});
      if (result.rateLimited) {
        return jsonResponse(
          { error: "Too many feedback submissions. Please try again later." },
          429
        );
      }
      return jsonResponse(result, 200);
    }

    if (request.method === "GET" && url.pathname === "/internal/list") {
      const limit = Number(url.searchParams.get("limit") || 50);
      return jsonResponse(this.listEntries(limit), 200);
    }

    return jsonResponse({ error: "Not found" }, 404);
  }
}
