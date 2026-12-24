/**
 * Shared protocol constants, validation, and competition ranking helpers
 * for Brain Age Multiplayer (Cloudflare Workers + Durable Objects).
 */

export const PROTOCOL_VERSION = 1;
export const DEFAULT_CLIENT_TAG = "byor";
export const MAX_PLAYERS = 16;
export const DS_FPS = 59.826098;
export const SCORE_DNF = 0xfffe;
export const SCORE_LEFT = 0xffff;
export const MAX_VALID_FRAMES = 0x8c9f; // 35,999 frames (9m 59.98s)

export const STATUS_RACING = 0;
export const STATUS_FINISHED = 1;
export const STATUS_DNF = 2;
export const STATUS_LEFT = 3;

export const CODE_ALPHABET = "23456789ABCDEFGHJKMNPQRSTUVWXYZ"; // 31 chars, no 0/O/1/I/L
export const PRIVATE_CODE_RE = /^[23456789ABCDEFGHJKMNPQRSTUVWXYZ]{4}$/;
export const ROOM_CODE_RE = /^(?:PUB-)?[23456789ABCDEFGHJKMNPQRSTUVWXYZ]{4}$/;

export const MODES = Object.freeze({
  calc30: Object.freeze({ id: "calc30", questionCount: 30, hardCapMs: 180_000 }),
  calc50: Object.freeze({ id: "calc50", questionCount: 50, hardCapMs: 270_000 }),
  calc100: Object.freeze({ id: "calc100", questionCount: 100, hardCapMs: 420_000 }),
});

export function resolveMode(rawMode) {
  const key = String(rawMode || "calc30").toLowerCase();
  return MODES[key] || null;
}

export function generateCode(length = 4) {
  const n = CODE_ALPHABET.length; // 31
  const limit = Math.floor(256 / n) * n; // 248 (unbiased rejection sampling)
  const buf = new Uint8Array(length * 2);
  let out = "";
  while (out.length < length) {
    crypto.getRandomValues(buf);
    for (let i = 0; i < buf.length && out.length < length; i++) {
      if (buf[i] < limit) {
        out += CODE_ALPHABET[buf[i] % n];
      }
    }
  }
  return out;
}

export function generateMatchSeed() {
  const buf = new Uint32Array(1);
  crypto.getRandomValues(buf);
  return (buf[0] >>> 0) || 0x13579bdf;
}

export function sanitizeName(raw) {
  const s = String(raw ?? "")
    .replace(/[^\x20-\x7e]/g, "")
    .trim()
    .slice(0, 10);
  return s.length > 0 ? s : "Player";
}

export function clampFavColor(raw) {
  const n = Number(raw);
  if (!Number.isFinite(n)) return 2;
  return Math.max(0, Math.min(15, Math.floor(n)));
}

export function isValidRoomCode(code) {
  return typeof code === "string" && ROOM_CODE_RE.test(code);
}

export function sanitizeClientTag(value) {
  const cleaned = String(value ?? "")
    .trim()
    .toLowerCase()
    .replace(/[^a-z0-9_-]/g, "")
    .slice(0, 24);
  return cleaned.length > 0 ? cleaned : DEFAULT_CLIENT_TAG;
}

export function extractOriginHost(request) {
  if (!request || !request.headers) return "";
  const candidates = [request.headers.get("Origin"), request.headers.get("Referer")];
  for (const raw of candidates) {
    if (!raw || typeof raw !== "string") continue;
    const trimmed = raw.trim();
    if (!trimmed || trimmed.toLowerCase() === "null") continue;
    try {
      const parsed = new URL(trimmed);
      if (parsed.hostname) {
        return parsed.hostname.toLowerCase().replace(/\.$/, "");
      }
    } catch {
      try {
        const parsed = new URL(`https://${trimmed}`);
        if (parsed.hostname) {
          return parsed.hostname.toLowerCase().replace(/\.$/, "");
        }
      } catch {
        /* ignore malformed header */
      }
    }
  }
  return "";
}

export function parseBlocklist(raw) {
  if (!raw) return [];
  if (Array.isArray(raw)) {
    return raw
      .map((entry) => String(entry ?? "").trim().toLowerCase())
      .filter(Boolean);
  }
  return String(raw)
    .split(/[\s,]+/)
    .map((entry) => entry.trim().toLowerCase())
    .filter(Boolean);
}

function normalizeOriginPattern(entry) {
  const trimmed = String(entry ?? "").trim().toLowerCase();
  if (!trimmed) return "";
  if (trimmed.startsWith("*.")) {
    const suffix = trimmed.slice(2).replace(/\/.*$/, "").replace(/:\d+$/, "").replace(/\.$/, "");
    return suffix ? `*.${suffix}` : "";
  }
  if (trimmed.includes("://")) {
    try {
      const parsed = new URL(trimmed);
      return parsed.hostname ? parsed.hostname.toLowerCase().replace(/\.$/, "") : "";
    } catch {
      return "";
    }
  }
  return trimmed.replace(/\/.*$/, "").replace(/:\d+$/, "").replace(/\.$/, "");
}

export function matchesBlockedOrigin(host, list) {
  const normalizedHost = String(host ?? "").trim().toLowerCase().replace(/\.$/, "");
  if (!normalizedHost) return false;
  const entries = Array.isArray(list) ? list : parseBlocklist(list);
  for (const rawEntry of entries) {
    const pattern = normalizeOriginPattern(rawEntry);
    if (!pattern) continue;
    if (pattern.startsWith("*.")) {
      const suffix = pattern.slice(2);
      if (normalizedHost.endsWith(`.${suffix}`) && normalizedHost.length > suffix.length + 1) {
        return true;
      }
    } else if (normalizedHost === pattern) {
      return true;
    }
  }
  return false;
}

export function matchesBlockedClientId(clientTag, list) {
  const normalizedTag = String(clientTag ?? "").trim().toLowerCase();
  if (!normalizedTag) return false;
  const entries = Array.isArray(list) ? list : parseBlocklist(list);
  return entries.some((entry) => entry === normalizedTag);
}

export function computeStandings(players) {
  const active = [];
  for (let aid = 0; aid < MAX_PLAYERS; aid++) {
    const p = players[aid];
    if (!p || !p.present) continue;
    let sortGroup = 3;
    if (p.status === STATUS_FINISHED && p.finishFrames < SCORE_DNF) {
      sortGroup = 0;
    } else if (p.status === STATUS_RACING) {
      sortGroup = 1;
    } else if (p.status === STATUS_DNF || p.finishFrames === SCORE_DNF) {
      sortGroup = 2;
    }
    active.push({
      aid,
      name: p.name,
      favColor: p.favColor,
      solved: p.solved,
      finishFrames: p.finishFrames,
      status: p.status,
      sortGroup,
      rank: 0,
    });
  }

  active.sort((a, b) => {
    if (a.sortGroup !== b.sortGroup) return a.sortGroup - b.sortGroup;
    if (a.sortGroup === 0) {
      if (a.finishFrames !== b.finishFrames) return a.finishFrames - b.finishFrames;
      return a.aid - b.aid;
    }
    if (a.sortGroup === 1 || a.sortGroup === 2) {
      if (b.solved !== a.solved) return b.solved - a.solved;
      return a.aid - b.aid;
    }
    return a.aid - b.aid;
  });

  for (let i = 0; i < active.length; i++) {
    if (active[i].sortGroup === 0) {
      if (
        i > 0 &&
        active[i - 1].sortGroup === 0 &&
        active[i].finishFrames === active[i - 1].finishFrames
      ) {
        active[i].rank = active[i - 1].rank;
      } else {
        active[i].rank = i + 1;
      }
    }
  }
  return active;
}

export const CORS_HEADERS = Object.freeze({
  "Access-Control-Allow-Origin": "*",
  "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
  "Access-Control-Allow-Headers": "Content-Type, Authorization, X-Client-Id",
});

export function jsonResponse(body, status = 200) {
  return new Response(JSON.stringify(body), {
    status,
    headers: {
      "Content-Type": "application/json; charset=utf-8",
      "Cache-Control": "no-store",
      ...CORS_HEADERS,
    },
  });
}
