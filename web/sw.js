/**
 * Offline-first Service Worker for Brain Age Web PWA.
 *
 * - Resolves all cached URLs relative to `self.registration.scope` so offline
 *   caching works identically at `/` and GitHub Pages subpaths (`/<repo>/`).
 * - Caches the app shell, WASM runtime, worklets, manifest, and icons for
 *   offline play (user ROMs & SRAM live in IndexedDB).
 * - Uses network-first on localhost / hard-refresh so local development never
 *   gets stuck on stale WASM or scripts, and cache-first with background
 *   refresh on HTTPS hosts.
 */

const CACHE_NAME = "brainage-pwa-v5";

const SHELL_PATHS = [
  "./",
  "./index.html",
  "./style.css",
  "./main.js",
  "./net.js",
  "./nds-header.js",
  "./audio-worklet.js",
  "./mic-worklet.js",
  "./manifest.webmanifest",
  "./favicon.svg",
  "./icon.svg",
  "./wasm/nitrofs_manifest.json",
  "./wasm/brainage.js",
  "./wasm/brainage.wasm",
  "./wasm/apple-touch-icon.png",
  "./wasm/icon-192.png",
  "./wasm/icon-512.png",
];

function scopedUrl(relPath) {
  return new URL(relPath, self.registration.scope).href;
}

self.addEventListener("install", (event) => {
  event.waitUntil(
    caches.open(CACHE_NAME).then(async (cache) => {
      await Promise.allSettled(
        SHELL_PATHS.map(async (relPath) => {
          try {
            const url = scopedUrl(relPath);
            const res = await fetch(url, { cache: "no-cache" });
            if (res && res.ok) {
              await cache.put(url, res);
            }
          } catch (_) {
            // Optional asset not yet built or offline during install
          }
        })
      );
    }).then(() => self.skipWaiting())
  );
});

self.addEventListener("activate", (event) => {
  event.waitUntil(
    caches.keys().then((keys) =>
      Promise.all(
        keys
          .filter((k) => k !== CACHE_NAME)
          .map((k) => caches.delete(k))
      )
    ).then(() => self.clients.claim())
  );
});

self.addEventListener("message", (event) => {
  if (event.data && event.data.type === "SKIP_WAITING") {
    self.skipWaiting();
  }
});

function isLocalHost(hostname) {
  return (
    hostname === "localhost" ||
    hostname === "127.0.0.1" ||
    hostname === "[::1]" ||
    hostname.endsWith(".local")
  );
}

self.addEventListener("fetch", (event) => {
  const req = event.request;
  if (req.method !== "GET") return;

  const url = new URL(req.url);
  if (url.origin !== self.location.origin) return;
  if (url.pathname.includes("/api/") || url.pathname.includes("/ws/") || url.pathname.endsWith("/mp-config.js")) return;

  const isNav = req.mode === "navigate";
  const preferNetwork =
    isNav ||
    req.cache === "reload" ||
    req.cache === "no-cache" ||
    isLocalHost(url.hostname);

  if (preferNetwork) {
    // Network-first with automatic Cache Storage fallback for offline resilience
    event.respondWith(
      fetch(req)
        .then((res) => {
          if (res && res.ok && res.type === "basic") {
            const clone = res.clone();
            caches.open(CACHE_NAME).then((cache) => cache.put(req, clone)).catch(() => {});
          }
          return res;
        })
        .catch(async () => {
          const cached = await caches.match(req);
          if (cached) return cached;
          if (isNav) {
            return (
              (await caches.match(scopedUrl("./"))) ||
              (await caches.match(scopedUrl("./index.html")))
            );
          }
          throw new Error("Offline and not cached");
        })
    );
    return;
  }

  // Production non-localhost static assets: cache-first with background refresh
  event.respondWith(
    caches.match(req).then((cached) => {
      const netFetch = fetch(req)
        .then((res) => {
          if (res && res.ok && res.type === "basic") {
            const clone = res.clone();
            caches.open(CACHE_NAME).then((cache) => cache.put(req, clone)).catch(() => {});
          }
          return res;
        })
        .catch(() => cached);
      return cached || netFetch;
    })
  );
});
