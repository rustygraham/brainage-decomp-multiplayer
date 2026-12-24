/**
 * Brain Age Multiplayer — Cloudflare Workers Edge Entrypoint.
 *
 * Routes:
 *   GET  /health          -> { ok: true, service: "brainage-multiplayer", version: 1, protocolVersion: 1 }
 *   GET  /api/status      -> live public queue counts per mode
 *   POST /api/rooms       -> create private 4-character room
 *   POST /api/matchmake   -> assign open public room via MatchmakerDO
 *   POST /api/feedback    -> submit in-app feedback report to FeedbackDO (+ optional webhook)
 *   GET  /api/feedback    -> admin-authenticated viewer (JSON or escaped HTML table)
 *   GET  /ws/room/:code   -> validate upgrade + code + version at edge, forward to BattleRoomDO
 */

import { MatchmakerDO } from "./matchmaker.js";
import { BattleRoomDO } from "./battle_room.js";
import { FeedbackDO } from "./feedback.js";
import {
  CORS_HEADERS,
  PROTOCOL_VERSION,
  extractOriginHost,
  generateCode,
  isValidRoomCode,
  jsonResponse,
  matchesBlockedClientId,
  matchesBlockedOrigin,
  parseBlocklist,
  resolveMode,
  sanitizeClientTag,
} from "./protocol.js";

export { MatchmakerDO, BattleRoomDO, FeedbackDO };

const FEEDBACK_MAX_BYTES = 4096;
const FEEDBACK_CATEGORIES = new Set(["bug", "suggestion", "multiplayer", "other"]);
const FEEDBACK_APP_INFO_KEYS = new Set([
  "scene",
  "sceneName",
  "handedness",
  "layout",
  "mode",
  "viewport",
  "platform",
  "online",
  "theme",
  "romLoaded",
  "originHost",
  "clientTag",
]);
const textEncoder = new TextEncoder();

async function sha256Hex(str) {
  const digest = await crypto.subtle.digest("SHA-256", textEncoder.encode(String(str || "")));
  return Array.from(new Uint8Array(digest))
    .map((b) => b.toString(16).padStart(2, "0"))
    .join("");
}

async function constantTimeSecretMatch(candidate, expected) {
  if (typeof candidate !== "string" || typeof expected !== "string" || !candidate || !expected) {
    return false;
  }
  const [aBuf, bBuf] = await Promise.all([
    crypto.subtle.digest("SHA-256", textEncoder.encode(candidate)),
    crypto.subtle.digest("SHA-256", textEncoder.encode(expected)),
  ]);
  const a = new Uint8Array(aBuf);
  const b = new Uint8Array(bBuf);
  let diff = a.length ^ b.length;
  for (let i = 0; i < a.length; i++) {
    diff |= a[i] ^ b[i];
  }
  return diff === 0;
}

function sanitizeAppInfo(raw) {
  if (!raw || typeof raw !== "object" || Array.isArray(raw)) return {};
  const out = {};
  for (const [key, val] of Object.entries(raw)) {
    if (!FEEDBACK_APP_INFO_KEYS.has(key)) continue;
    if (typeof val === "boolean") {
      out[key] = val;
    } else if (typeof val === "number" && Number.isFinite(val)) {
      out[key] = val;
    } else if (typeof val === "string") {
      out[key] = val.replace(/[\u0000-\u001f\u007f]/g, "").trim().slice(0, 80);
    }
  }
  const encoded = JSON.stringify(out);
  return encoded.length <= 1024 ? out : {};
}

function escapeHtml(raw) {
  return String(raw ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#39;");
}

function renderFeedbackHtml(items) {
  const rows = items
    .map((item) => {
      const ts = new Date(item.createdAt || 0).toISOString().replace("T", " ").slice(0, 19) + " UTC";
      const info =
        item.appInfo && Object.keys(item.appInfo).length > 0
          ? JSON.stringify(item.appInfo)
          : "—";
      return `<tr>
        <td class="mono">${escapeHtml(ts)}</td>
        <td><span class="cat cat-${escapeHtml(item.category)}">${escapeHtml(item.category)}</span></td>
        <td class="msg">${escapeHtml(item.message)}</td>
        <td>${escapeHtml(item.contact || "—")}</td>
        <td class="mono info">${escapeHtml(info)}</td>
      </tr>`;
    })
    .join("\n");

  return `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Brain Age Feedback Reports</title>
<style>
  body { font-family: system-ui, -apple-system, Segoe UI, sans-serif; margin: 24px; background: #f6f8fb; color: #18202b; }
  h1 { font-size: 20px; margin: 0 0 6px; }
  p.sub { margin: 0 0 16px; color: #616e82; font-size: 13px; }
  table { width: 100%; border-collapse: collapse; background: #fff; border: 1px solid #d9e0ea; border-radius: 10px; overflow: hidden; }
  th, td { padding: 10px 12px; border-bottom: 1px solid #e6ebf2; text-align: left; vertical-align: top; font-size: 13px; }
  th { background: #eef2f7; font-weight: 600; font-size: 12px; text-transform: uppercase; letter-spacing: .05em; color: #424e60; }
  td.msg { white-space: pre-wrap; max-width: 460px; overflow-wrap: anywhere; }
  td.info { font-size: 11px; color: #424e60; max-width: 260px; overflow-wrap: anywhere; }
  .mono { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; font-size: 12px; white-space: nowrap; }
  .cat { display: inline-block; padding: 2px 8px; border-radius: 999px; font-weight: 600; font-size: 11px; text-transform: uppercase; background: #e7eef5; color: #3b5874; }
  .cat-bug { background: #fce8e6; color: #c4332b; }
  .cat-multiplayer { background: #e2f3ea; color: #1e7e4e; }
  .cat-suggestion { background: #fbf0d9; color: #9a6700; }
</style>
</head>
<body>
  <h1>Brain Age Feedback Reports</h1>
  <p class="sub">Showing ${items.length} recent ${items.length === 1 ? "submission" : "submissions"}.</p>
  <table>
    <thead>
      <tr><th>Time</th><th>Category</th><th>Message</th><th>Contact</th><th>App Info</th></tr>
    </thead>
    <tbody>
      ${rows || '<tr><td colspan="5">No feedback submissions yet.</td></tr>'}
    </tbody>
  </table>
</body>
</html>`;
}

async function forwardFeedbackWebhook(webhookUrl, entry) {
  try {
    const parsed = new URL(webhookUrl);
    if (parsed.protocol !== "https:" && parsed.protocol !== "http:") return;
    const infoPairs = Object.entries(entry.appInfo || {})
      .map(([k, v]) => `${k}=${v}`)
      .join(", ");
    const lines = [
      `**[Brain Age Feedback · ${entry.category.toUpperCase()}]** (\`${entry.id}\`)`,
      entry.message,
      entry.contact ? `Contact: ${entry.contact}` : null,
      infoPairs ? `App Info: ${infoPairs}` : null,
    ].filter(Boolean);
    const content = lines.join("\n").slice(0, 1900);
    await fetch(webhookUrl, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        content,
        id: entry.id,
        category: entry.category,
        message: entry.message,
        contact: entry.contact,
        appInfo: entry.appInfo,
      }),
    });
  } catch {
    /* webhook delivery is best-effort and never breaks user response */
  }
}

function checkClientAllowed(request, env, extraClientTag = "") {
  const url = new URL(request.url);
  const originHost = extractOriginHost(request);
  const rawHeaderClient = request.headers.get("X-Client-Id") || "";
  const rawQueryClient = url.searchParams.get("client") || "";
  const rawClient = rawHeaderClient || rawQueryClient || extraClientTag || "";
  const sanitizedProvided = rawClient ? sanitizeClientTag(rawClient) : "";
  const clientTag = sanitizeClientTag(rawClient);

  const blockedOrigins = parseBlocklist(env?.BLOCKED_ORIGINS);
  if (blockedOrigins.length > 0 && matchesBlockedOrigin(originHost, blockedOrigins)) {
    return {
      allowed: false,
      originHost,
      clientTag,
      response: jsonResponse(
        {
          ok: false,
          error: "This client fork is blocked from the shared server.",
        },
        403
      ),
    };
  }

  const blockedClientIds = parseBlocklist(env?.BLOCKED_CLIENT_IDS);
  if (
    blockedClientIds.length > 0 &&
    (matchesBlockedClientId(rawClient, blockedClientIds) ||
      matchesBlockedClientId(sanitizedProvided, blockedClientIds))
  ) {
    return {
      allowed: false,
      originHost,
      clientTag,
      response: jsonResponse(
        {
          ok: false,
          error: "This client fork is blocked from the shared server.",
        },
        403
      ),
    };
  }

  return {
    allowed: true,
    originHost,
    clientTag,
    response: null,
  };
}

function checkProtocolVersion(rawVersion) {
  if (rawVersion === undefined || rawVersion === null || rawVersion === "") {
    return null;
  }
  if (Number(rawVersion) !== PROTOCOL_VERSION) {
    return jsonResponse(
      {
        ok: false,
        error: "Incompatible client version. Please refresh or update.",
        protocolVersion: PROTOCOL_VERSION,
      },
      426
    );
  }
  return null;
}

export default {
  async fetch(request, env, ctx) {
    const url = new URL(request.url);

    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: CORS_HEADERS });
    }

    if (request.method === "GET" && url.pathname === "/health") {
      return jsonResponse({
        ok: true,
        service: "brainage-multiplayer",
        version: PROTOCOL_VERSION,
        protocolVersion: PROTOCOL_VERSION,
      });
    }

    const isGatedPath = url.pathname.startsWith("/api/") || url.pathname.startsWith("/ws/");
    const clientGate = isGatedPath ? checkClientAllowed(request, env) : null;
    if (clientGate && !clientGate.allowed) {
      return clientGate.response;
    }

    if (request.method === "GET" && url.pathname === "/api/status") {
      const mmId = env.MATCHMAKER.idFromName("global-v1");
      const mmStub = env.MATCHMAKER.get(mmId);
      const mmRes = await mmStub.fetch("https://matchmaker.internal/internal/status", {
        method: "GET",
      });
      if (!mmRes.ok) {
        return jsonResponse({
          ok: false,
          queues: {
            calc30: { waiting: 0 },
            calc50: { waiting: 0 },
            calc100: { waiting: 0 },
          },
        }, 502);
      }
      const data = await mmRes.json();
      return new Response(JSON.stringify(data), {
        status: 200,
        headers: {
          "Content-Type": "application/json; charset=utf-8",
          "Cache-Control": "no-store",
          ...CORS_HEADERS,
        },
      });
    }

    if (request.method === "POST" && url.pathname === "/api/feedback") {
      let rawText = "";
      try {
        rawText = await request.text();
      } catch {
        return jsonResponse({ error: "Unable to read request body" }, 400);
      }
      if (textEncoder.encode(rawText).byteLength > FEEDBACK_MAX_BYTES) {
        return jsonResponse({ error: "Feedback payload too large (max 4096 bytes)" }, 413);
      }
      let body;
      try {
        body = JSON.parse(rawText);
      } catch {
        return jsonResponse({ error: "Invalid JSON body" }, 400);
      }
      if (!body || typeof body !== "object" || Array.isArray(body)) {
        return jsonResponse({ error: "Invalid JSON payload" }, 400);
      }

      // Honeypot check: silently succeed without persisting or forwarding
      const hpWebsite = typeof body.website === "string" ? body.website.trim() : "";
      const hpField = typeof body.hp === "string" ? body.hp.trim() : "";
      if (hpWebsite.length > 0 || hpField.length > 0) {
        return jsonResponse({ ok: true }, 200);
      }

      const rawCat = typeof body.category === "string" ? body.category.trim().toLowerCase() : "other";
      const category = FEEDBACK_CATEGORIES.has(rawCat) ? rawCat : "other";

      const message = typeof body.message === "string" ? body.message.trim() : "";
      if (message.length < 5 || message.length > 1000) {
        return jsonResponse(
          { error: "Message must be between 5 and 1000 characters" },
          400
        );
      }

      const contact = typeof body.contact === "string" ? body.contact.trim() : "";
      if (contact.length > 100) {
        return jsonResponse(
          { error: "Contact must be 100 characters or fewer" },
          400
        );
      }

      const appInfo = sanitizeAppInfo(body.appInfo);
      if (!appInfo.originHost && clientGate?.originHost) {
        appInfo.originHost = clientGate.originHost.slice(0, 80);
      }
      if (!appInfo.clientTag && clientGate?.clientTag) {
        appInfo.clientTag = clientGate.clientTag;
      }
      const clientIp =
        request.headers.get("CF-Connecting-IP") ||
        request.headers.get("X-Forwarded-For")?.split(",")[0]?.trim() ||
        "local";
      const ipKey = (await sha256Hex(clientIp)).slice(0, 32);

      const fbId = env.FEEDBACK.idFromName("global-v1");
      const fbStub = env.FEEDBACK.get(fbId);
      const fbRes = await fbStub.fetch("https://feedback.internal/internal/submit", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          ipKey,
          category,
          message,
          contact,
          appInfo,
          originHost: clientGate?.originHost || "",
          clientTag: clientGate?.clientTag || "byor",
        }),
      });
      const fbData = await fbRes.json().catch(() => ({ error: "Feedback storage error" }));
      if (!fbRes.ok) {
        return jsonResponse(fbData, fbRes.status);
      }

      const webhookUrl =
        typeof env.FEEDBACK_WEBHOOK_URL === "string" ? env.FEEDBACK_WEBHOOK_URL.trim() : "";
      if (webhookUrl && ctx && typeof ctx.waitUntil === "function") {
        ctx.waitUntil(
          forwardFeedbackWebhook(webhookUrl, {
            id: fbData.id,
            category,
            message,
            contact,
            appInfo,
          })
        );
      }

      return jsonResponse({ ok: true, id: fbData.id }, 200);
    }

    if (request.method === "GET" && url.pathname === "/api/feedback") {
      const adminKey =
        typeof env.FEEDBACK_ADMIN_KEY === "string" ? env.FEEDBACK_ADMIN_KEY.trim() : "";
      if (!adminKey) {
        return jsonResponse({ error: "Feedback admin viewer is not configured" }, 503);
      }

      const authHeader = request.headers.get("Authorization") || "";
      const bearerMatch = authHeader.match(/^Bearer\s+(.+)$/i);
      const candidateKey = (bearerMatch ? bearerMatch[1] : url.searchParams.get("key") || "").trim();
      const authorized = await constantTimeSecretMatch(candidateKey, adminKey);
      if (!authorized) {
        return jsonResponse({ error: "Unauthorized" }, 401);
      }

      const rawLimit = Number(url.searchParams.get("limit") || 50);
      const limit = Math.max(1, Math.min(200, Number.isFinite(rawLimit) ? Math.floor(rawLimit) : 50));
      const fbId = env.FEEDBACK.idFromName("global-v1");
      const fbStub = env.FEEDBACK.get(fbId);
      const fbRes = await fbStub.fetch(`https://feedback.internal/internal/list?limit=${limit}`, {
        method: "GET",
      });
      if (!fbRes.ok) {
        return jsonResponse({ error: "Feedback storage unavailable" }, 502);
      }
      const data = await fbRes.json();

      const formatParam = (url.searchParams.get("format") || "").toLowerCase();
      const accept = (request.headers.get("Accept") || "").toLowerCase();
      const wantsHtml =
        formatParam === "html" ||
        (formatParam !== "json" &&
          accept.includes("text/html") &&
          (!accept.includes("application/json") ||
            accept.indexOf("text/html") < accept.indexOf("application/json")));

      if (wantsHtml) {
        return new Response(renderFeedbackHtml(data.items || []), {
          status: 200,
          headers: {
            "Content-Type": "text/html; charset=utf-8",
            "Cache-Control": "no-store",
            "X-Content-Type-Options": "nosniff",
            ...CORS_HEADERS,
          },
        });
      }

      return jsonResponse(data, 200);
    }

    if (request.method === "POST" && url.pathname === "/api/rooms") {
      let body = {};
      try {
        body = await request.json();
      } catch {
        /* default mode */
      }
      if (body && typeof body.clientTag === "string" && body.clientTag.trim()) {
        const bodyGate = checkClientAllowed(request, env, body.clientTag);
        if (!bodyGate.allowed) return bodyGate.response;
      }
      const versionErr = checkProtocolVersion(body?.protocolVersion);
      if (versionErr) return versionErr;

      const mode = resolveMode(body.mode);
      if (!mode) {
        return jsonResponse({ error: "Invalid mode (expected calc30, calc50, or calc100)" }, 400);
      }
      const roomCode = generateCode(4);
      const id = env.BATTLE_ROOM.idFromName(roomCode);
      const stub = env.BATTLE_ROOM.get(id);
      await stub.fetch("https://battle-room.internal/internal/init", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ roomCode, isPrivate: true, mode: mode.id }),
      });
      return jsonResponse({
        roomCode,
        mode: mode.id,
        questionCount: mode.questionCount,
        wsPath: `/ws/room/${roomCode}`,
      });
    }

    if (request.method === "POST" && url.pathname === "/api/matchmake") {
      let body = {};
      try {
        body = await request.json();
      } catch {
        /* default mode */
      }
      if (body && typeof body.clientTag === "string" && body.clientTag.trim()) {
        const bodyGate = checkClientAllowed(request, env, body.clientTag);
        if (!bodyGate.allowed) return bodyGate.response;
      }
      const versionErr = checkProtocolVersion(body?.protocolVersion);
      if (versionErr) return versionErr;

      const mode = resolveMode(body.mode);
      if (!mode) {
        return jsonResponse({ error: "Invalid mode (expected calc30, calc50, or calc100)" }, 400);
      }
      const mmId = env.MATCHMAKER.idFromName("global-v1");
      const mmStub = env.MATCHMAKER.get(mmId);
      const mmRes = await mmStub.fetch("https://matchmaker.internal/internal/assign", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ mode: mode.id }),
      });
      if (!mmRes.ok) {
        return jsonResponse({ error: "Matchmaking unavailable" }, 502);
      }
      const assigned = await mmRes.json();

      // Ensure BattleRoomDO is initialized for this public room code
      const roomId = env.BATTLE_ROOM.idFromName(assigned.roomCode);
      const roomStub = env.BATTLE_ROOM.get(roomId);
      await roomStub.fetch("https://battle-room.internal/internal/init", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          roomCode: assigned.roomCode,
          isPrivate: false,
          mode: assigned.mode,
        }),
      });

      return jsonResponse({
        roomCode: assigned.roomCode,
        mode: assigned.mode,
        questionCount: assigned.questionCount,
        wsPath: `/ws/room/${assigned.roomCode}`,
      });
    }

    if (request.method === "GET" && url.pathname.startsWith("/ws/room/")) {
      const code = url.pathname.slice("/ws/room/".length).toUpperCase();
      if (!isValidRoomCode(code)) {
        return jsonResponse({ error: "Invalid room code" }, 400);
      }
      const versionErr = checkProtocolVersion(url.searchParams.get("v"));
      if (versionErr) return versionErr;

      if (request.headers.get("Upgrade")?.toLowerCase() !== "websocket") {
        return jsonResponse({ error: "WebSocket upgrade required" }, 426);
      }
      const id = env.BATTLE_ROOM.idFromName(code);
      const stub = env.BATTLE_ROOM.get(id);
      const forwardHeaders = new Headers(request.headers);
      forwardHeaders.set("X-Origin-Host", clientGate?.originHost || "");
      forwardHeaders.set("X-Client-Id", clientGate?.clientTag || "byor");
      return stub.fetch(new Request(request, { headers: forwardHeaders }));
    }

    return jsonResponse({ error: "Not found" }, 404);
  },
};
