# Brain Age Decomp — Multiplayer (BYOR Web Port)

Clean-room, Bring-Your-Own-ROM (BYOR) WebAssembly port of *Brain Age: Train Your Brain in Minutes a Day!* (Nintendo DS, USA Rev 1, Game Code `ANDE`) with **2–16 Player Online Multiplayer** powered by Cloudflare Workers & Durable Objects, built on top of [`brainage-decomp`](https://github.com/rustygraham/brainage-decomp).

> **Play in Your Browser:** Once GitHub Pages is enabled, this build is hosted at [`https://rustygraham.github.io/brainage-decomp-multiplayer/`](https://rustygraham.github.io/brainage-decomp-multiplayer/). Bring your own legally dumped retail USA Rev 1 `.nds` file — it stays 100% local in your browser. Includes the complete single-player experience (offline-capable PWA) plus 2–16 player online Calculation Battle.

## Related Repositories

| Repository | Description |
| :--- | :--- |
| [**`brainage-decomp`**](https://github.com/rustygraham/brainage-decomp) | 100% bit-for-bit matching ARM9 + ARM7 Nintendo DS decompilation |
| [**`brainage-decomp-web`**](https://github.com/rustygraham/brainage-decomp-web) | Standalone 100% offline, zero-backend single-player BYOR WebAssembly port |
| [**`brainage-decomp-multiplayer`**](https://github.com/rustygraham/brainage-decomp-multiplayer) *(this repo)* | Hosted BYOR WebAssembly port with 2–16 player online Calculation Battle |

## Clean-Room & Privacy Policy

- **Zero copyrighted assets included:** This repository contains **no** retail ROMs, BIOS dumps, audio/font/graphics data, or extracted NitroFS files. Every tracked file is pure text source code, build tooling, or hash metadata.
- **100% client-side ROM & saves:** Supply your own legally dumped `.nds` backup (`Brain Age (USA) (Rev 1)`, game code `ANDE`). Verification, NitroFS mounting, emulation, and 256 KiB SRAM saves run entirely locally inside your browser (IndexedDB + WebAssembly) with zero ROM uploads.
- **Authoritative minimal room signaling:** Online rooms exchange only lightweight JSON match state (nickname, room code, deterministic match seed, progress count, and finish frames) over WebSockets — never ROM data.

## Online Multiplayer Modes (2–16 Players)

All multiplayer menus, touch keypads, player rosters, countdowns, and 16-player post-match scoreboards run natively inside the DS screens:

- **Calculation Battle × 30**, **Calculation Battle × 50**, and **Calculation Battle × 100**
- **Public Match:** Instant global matchmaking (`2–16` players) with ready-up countdown acceleration and synchronized match launch.
- **Private Rooms:** Create or join 4-character unambiguous room codes (`23456789ABCDEFGHJKMNPQRSTUVWXYZ`, no `0/O/1/I/L`) with one-tap **Copy Link** (`?room=XXXX` deep links) and host-controlled **Start Match**.
- **Authentic Determinism & Scoreboard:** All players receive the exact same server-issued `matchSeed` (bit-for-bit identical problem sequence), live `#X out of N` ranking, DNF grace protection, and a paged 16-player DS scoreboard with **Play Again** and **Leave**.

## Deploy Backend (Cloudflare Workers + Durable Objects — 2 Steps)

Requires **Node.js 18+** and a free Cloudflare account (`server/wrangler.toml` uses SQLite-backed Durable Objects + WebSocket Hibernation with production timers enabled by default):

```bash
# 1. Install Wrangler and authenticate with Cloudflare
cd server
npm install
npx wrangler login

# 2. Deploy the Worker & Durable Objects (note the printed *.workers.dev URL)
npx wrangler deploy
```

### Feedback Setup (Optional — 2 Steps)

The quickbar includes an in-app **Feedback** button backed by `FeedbackDO` on the same Worker (`POST /api/feedback`, stored in SQLite with per-IP rate limiting and honeypot filtering).

```bash
# 1. Set an admin key to view reports at https://<your-worker>.workers.dev/api/feedback?key=<key>
#    (or via header: Authorization: Bearer <key>; returns an HTML table in browsers or ?format=json)
cd server
npx wrangler secret put FEEDBACK_ADMIN_KEY

# 2. (Optional) Forward new reports to a Discord or JSON webhook
npx wrangler secret put FEEDBACK_WEBHOOK_URL
```

## Deploy Frontend (GitHub Pages — 2 Steps)

This repository includes a GitHub Actions workflow ([`.github/workflows/deploy-pages.yml`](.github/workflows/deploy-pages.yml)) that compiles `brainage.wasm` with Emscripten `7.0.1`, writes `web/wasm/mp-config.js`, generates PWA icons, and publishes `web/` automatically.

1. In your GitHub repository:
   - Open **Settings → Secrets and variables → Actions → Variables** and create a repository variable named **`MP_SERVER_URL`** set to your deployed Cloudflare Worker URL (e.g., `https://brainage-multiplayer-server.<your-subdomain>.workers.dev`) — or update `DEFAULT_PROD_SERVER_URL` in `web/net.js`.
   - *(Optional)* Create a repository variable named **`MP_CLIENT_TAG`** (1–24 lowercase `[a-z0-9_-]`, defaults to `byor`) to tag requests from your deployment without modifying `web/net.js`.
   - Open **Settings → Pages → Build and deployment** and set **Source** to **GitHub Actions**.
2. Push to `main` (or run **Deploy to GitHub Pages** manually in the **Actions** tab). Your site will publish cleanly at `https://<user>.github.io/<repo>/`.

## Shared Server, Forks, & Moderation

The Cloudflare Workers backend is open by default so the official BYOR site, community forks, and custom deployments can all matchmake and race together on the same shared server with zero allowlist setup:

- **Connecting a Fork or Custom Build:** Point `MP_SERVER_URL` at the shared Worker URL and optionally pass `--client-tag <slug>` to `tools/build_wasm.py --copy-web` (or set the `MP_CLIENT_TAG` Actions variable, or append `?client=<slug>` locally). Clients automatically send `X-Client-Id`, `clientTag`, and `protocolVersion: 1` across HTTP and WebSocket handshakes.
- **Protocol Version Enforcement:** `GET /health` exposes `protocolVersion: 1`. Clients sending an incompatible version receive HTTP `426` (`POST /api/matchmake`, `POST /api/rooms`, `GET /ws/room/:code?v=...`) or WebSocket close `4003` (`join`), surfacing a clear refresh/update prompt in the DS lobby.
- **Zero-Redeploy Edge Moderation:** `BLOCKED_ORIGINS` and `BLOCKED_CLIENT_IDS` are intentionally omitted from `server/wrangler.toml` so they default to empty (all forks allowed) and can be updated instantly via Cloudflare Secrets without redeploying:

```bash
cd server

# Block abusive fork hostnames or wildcard subdomains (comma- or newline-separated)
# Example value: evil-fork.github.io,*.bad-domain.com
npx wrangler secret put BLOCKED_ORIGINS

# Block specific client tags (comma- or newline-separated, case-insensitive exact match)
# Example value: cheater-mod
npx wrangler secret put BLOCKED_CLIENT_IDS

# Inspect live origin-tagged anti-cheat warnings (finish_rejected; zero IPs or personal data)
npx wrangler tail
```

Blocked origins and client tags are rejected with HTTP `403` at the Worker edge before any Durable Object (`MatchmakerDO`, `BattleRoomDO`, or `FeedbackDO`) is invoked, while `GET /health` and CORS `OPTIONS` preflights remain open.

## Local Development

Requires **Python 3**, **Node.js 18+**, and the **Emscripten SDK** (`emcc` on `PATH`, or `$EMSDK` set; on Windows activate `emsdk_env.bat` first).

```bash
# 1. Compile the WebAssembly runtime, copy assets, and generate PWA icons into web/wasm/
python tools/build_wasm.py --copy-web

# 2. Start the local Cloudflare Worker + Durable Objects dev server (Terminal 1)
cd server && npm install && npx wrangler dev --port 8787

# 3. Serve web/ locally (Terminal 2 — connects to http://127.0.0.1:8787 automatically)
python tools/serve_web.py --port 8080
```

Then open `http://127.0.0.1:8080/` in your browser (override the server endpoint anytime via `?server=https://...`). To test GitHub Pages subpath hosting locally:

```bash
python tools/serve_web.py --port 8080 --base-path /brainage-decomp-multiplayer/
```

## Controls & Features

- **Stylus / Touch Input:** Direct drawing and tapping on the touch screen with high-frequency pointer sampling (`getCoalescedEvents()`) and **Automatic Stylus Palm Rejection** (`Auto` default, configurable to `Off` or `Stylus only` in Settings).
- **Keyboard Shortcuts:**
  - In **Join Code** and **Edit Name** lobby screens: type directly on your PC keyboard (`A–Z`, `a–z`, `0–9`, `Space`, `Backspace`, `Enter`, `Escape`).
  - In game menus & exercises: `Arrow Keys` (D-Pad), `Z`/`X` (`A`/`B`), `A`/`S` (`Y`/`X`), `Enter`/`Shift` (`Start`/`Select`), `Q`/`W` (`L`/`R`), `Space` (Pause/Resume), `M` (Mute).
- **Book Ergonomics:** Hold-to-Move (`~330ms` bottom pill), Hold-to-Resize (`~330ms` bottom corner arc), press-and-hold (`~330ms`) on every quickbar control (Sound, Feedback, Handedness L ↔ R, and Settings — with Light/Dark theme inside Settings), and Compact/Mobile adaptation.
- **Opt-In Microphone & Offline PWA:** Opt-in `11,025 Hz` `AudioWorklet` mic capture, automatic IndexedDB 256 KiB SRAM saves with rolling backups + `.sav` Export/Import, and installable offline PWA support.

## Repository Layout

- `src/decomp/` — Clean-room C/C++ game, middleware (Decuma HWR & ASR HMM), BSS, and header snapshot
- `src/platform/` — Virtualized DS MMIO/VRAM/OAM/Palette backing, 2D/3D PPU, audio/mic/input/FS/SRAM HLE, runtime menu/NFTR UI (`menu_patch.c`, `web_ui.c`), virtual `WhComm` & scoreboard (`web_net.c`), and DS-native Online Lobby (`web_lobby.c`)
- `server/` — Cloudflare Workers + SQLite Durable Objects backend (`MatchmakerDO`, `BattleRoomDO`, `FeedbackDO`, `protocol.js`)
- `tools/` — Emscripten build script (`build_wasm.py`), local dev server (`serve_web.py`), and automated protocol/E2E/regression test suites
- `assets/` — Clean-room NitroFS file path & SHA-256 manifest (`nitrofs_manifest.json`)
- `web/` — Ceramic Frost UI, WebAssembly loader, WebSocket bridge (`net.js`), worklets, PWA manifest, and subpath-safe service worker
- `.github/workflows/` — GitHub Pages CI build & deployment workflow
