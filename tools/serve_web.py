#!/usr/bin/env python3
"""Minimal local static dev server for brainage-web BYOR browser shell.

Serves `web/` directly (matching GitHub Pages 1:1) at `--base-path` (default `/`).

Usage:
  python tools/build_wasm.py --copy-web
  python tools/serve_web.py --port 8080
  python tools/serve_web.py --port 8080 --base-path /brainage-web/
"""

from __future__ import annotations

import argparse
import http.server
import mimetypes
import socketserver
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
WEB_DIR = REPO_ROOT / "web"


def normalize_base_path(raw: str) -> str:
    s = (raw or "/").strip()
    if not s.startswith("/"):
        s = "/" + s
    s = s.rstrip("/")
    return s  # "" for root "/", or "/brainage-web"


def make_handler(base_path: str):
    class BrainAgeRequestHandler(http.server.SimpleHTTPRequestHandler):
        def __init__(self, *args, **kwargs):
            super().__init__(*args, directory=str(WEB_DIR), **kwargs)

        def _split_url(self) -> tuple[str, str]:
            if "?" in self.path:
                p, q = self.path.split("?", 1)
                return p, "?" + q
            return self.path, ""

        def _rewrite_for_base(self) -> bool:
            if not base_path:
                return True
            clean_path, query = self._split_url()
            if clean_path == base_path:
                self.send_response(301)
                self.send_header("Location", base_path + "/" + query)
                self.end_headers()
                return False
            if not clean_path.startswith(base_path + "/"):
                self.send_error(404, f"Not found outside base path {base_path}/")
                return False
            stripped = clean_path[len(base_path) :] or "/"
            self.path = stripped + query
            return True

        def do_GET(self) -> None:
            if not self._rewrite_for_base():
                return
            super().do_GET()

        def do_HEAD(self) -> None:
            if not self._rewrite_for_base():
                return
            super().do_HEAD()

        def end_headers(self) -> None:
            self.send_header("Cache-Control", "no-store")
            clean_path = self.path.split("?", 1)[0]
            if clean_path == "/sw.js":
                self.send_header("Service-Worker-Allowed", (base_path or "") + "/")
            super().end_headers()

    return BrainAgeRequestHandler


class ReusableThreadingTCPServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


def main() -> int:
    parser = argparse.ArgumentParser(description="Serve brainage-web BYOR browser shell locally.")
    parser.add_argument("--port", type=int, default=8080, help="Port to listen on (default: 8080)")
    parser.add_argument("--host", default="127.0.0.1", help="Host interface (default: 127.0.0.1)")
    parser.add_argument(
        "--base-path",
        default="/",
        help="URL mount prefix, e.g. / or /brainage-web/ (default: /)",
    )
    args = parser.parse_args()

    mimetypes.add_type("application/wasm", ".wasm")
    mimetypes.add_type("application/javascript", ".js")
    mimetypes.add_type("application/javascript", ".mjs")
    mimetypes.add_type("application/manifest+json", ".webmanifest")
    mimetypes.add_type("image/svg+xml", ".svg")

    wasm_path = WEB_DIR / "wasm" / "brainage.wasm"
    if not wasm_path.exists():
        print("WARNING: web/wasm/brainage.wasm not found. Run `python tools/build_wasm.py --copy-web` first.")

    base_path = normalize_base_path(args.base_path)
    handler_cls = make_handler(base_path)
    url_suffix = f"{base_path}/" if base_path else "/"

    with ReusableThreadingTCPServer((args.host, args.port), handler_cls) as httpd:
        print(f"Serving brainage-web at http://{args.host}:{args.port}{url_suffix} (Ctrl+C to stop)")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("\nServer stopped.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
