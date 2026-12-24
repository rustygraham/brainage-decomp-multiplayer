#!/usr/bin/env python3
"""Generate the clean-room 1200x630 Open Graph social card into gitignored web/wasm/og-card.png."""
import argparse
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

BRAIN_SVG = """
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32" width="248" height="248" style="flex:0 0 auto;display:block;" aria-hidden="true">
  <defs>
    <linearGradient id="steelBlue_og" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#4D6E8F" />
      <stop offset="100%" stop-color="#36526E" />
    </linearGradient>
    <clipPath id="tileClip_og"><rect x="1" y="1" width="30" height="30" rx="7" /></clipPath>
  </defs>
  <g clip-path="url(#tileClip_og)">
    <rect x="1" y="1" width="15" height="30" fill="#FFFFFF" />
    <rect x="16" y="1" width="15" height="30" fill="url(#steelBlue_og)" />
    <path fill="url(#steelBlue_og)" d="M15.2 8.2C15.2 5.9 13.6 4.8 11.6 4.8 9.3 4.8 7.6 6.2 7.6 8.3 5.4 8.5 4.2 10.1 4.2 12.2 4.2 14.1 5.0 15.3 6.2 16.0 5.0 16.7 4.2 17.9 4.2 19.8 4.2 21.9 5.4 23.5 7.6 23.7 7.6 25.8 9.3 27.2 11.6 27.2 13.6 27.2 15.2 26.1 15.2 23.8V8.2Z" />
    <path fill="#FFFFFF" d="M16.8 8.2C16.8 5.9 18.4 4.8 20.4 4.8 22.7 4.8 24.4 6.2 24.4 8.3 26.6 8.5 27.8 10.1 27.8 12.2 27.8 14.1 27.0 15.3 25.8 16.0 27.0 16.7 27.8 17.9 27.8 19.8 27.8 21.9 26.6 23.5 24.4 23.7 24.4 25.8 22.7 27.2 20.4 27.2 18.4 27.2 16.8 26.1 16.8 23.8V8.2Z" />
  </g>
  <rect x="1.5" y="1.5" width="29" height="29" rx="6.5" fill="none" stroke="#9FB0C3" stroke-width="1.5" />
</svg>
"""

CARD_HTML = f"""<!doctype html>
<html><head><meta charset="utf-8"><style>
* {{ box-sizing: border-box; margin: 0; padding: 0; }}
html, body {{
  width: 1200px; height: 630px; overflow: hidden;
  font-family: "Inter", "Segoe UI Variable Display", "Segoe UI", "Liberation Sans", "DejaVu Sans", system-ui, -apple-system, sans-serif;
  -webkit-font-smoothing: antialiased;
  background: #EEF2F7;
  color: #111827;
}}
.mono {{
  font-family: "DejaVu Sans Mono", "Liberation Mono", "Cascadia Mono", "Consolas", monospace;
}}
.card {{
  position: relative;
  width: 1200px; height: 630px;
  padding: 64px 76px 56px 84px;
  display: flex; align-items: center; gap: 52px;
}}
.top-band {{
  position: absolute; left: 0; right: 0; top: 0; height: 14px;
  background: #3D5A7A;
}}
.stack {{
  display: flex; flex-direction: column; align-items: flex-start;
  flex: 1 1 auto; min-width: 0;
}}
.title {{
  font-size: 92px; font-weight: 850; line-height: 1.0;
  letter-spacing: -0.036em; color: #111827;
  white-space: nowrap;
}}
.support {{
  margin-top: 20px;
  font-size: 36px; font-weight: 700; line-height: 1.18;
  letter-spacing: -0.02em; color: #3D5A7A;
  white-space: nowrap;
}}
.sub {{
  margin-top: 16px;
  font-size: 34px; font-weight: 600; line-height: 1.15;
  letter-spacing: -0.014em; color: #3B4B5C;
  white-space: nowrap;
}}
.cta-pill {{
  margin-top: 34px;
  display: inline-flex; align-items: center; gap: 16px;
  background: #3D5A7A; color: #FFFFFF;
  padding: 20px 36px; border-radius: 999px;
  font-size: 36px; font-weight: 700; letter-spacing: -0.02em; line-height: 1;
}}
.cta-arrow {{ color: #FFFFFF; font-size: 38px; font-weight: 800; line-height: 1; }}
</style></head>
<body>
  <div class="card">
    <div class="top-band"></div>
    {BRAIN_SVG}
    <div class="stack">
      <div class="title">Play Brain Age</div>
      <div class="support">Singleplayer + Multiplayer up to 16 players</div>
      <div class="sub">Bring your own ROM</div>
      <div class="cta-pill mono">brainage.grahamrust.me <span class="cta-arrow">&rarr;</span></div>
    </div>
  </div>
</body></html>"""


def find_browser() -> str:
    candidates = [
        os.environ.get("CHROME_BIN", ""),
        "google-chrome",
        "google-chrome-stable",
        "chromium",
        "chromium-browser",
        r"C:\Program Files\Google\Chrome\Application\chrome.exe",
        r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    ]
    for c in candidates:
        if not c:
            continue
        if Path(c).is_file():
            return c
        found = shutil.which(c)
        if found:
            return found
    raise RuntimeError("No Chromium/Chrome browser found to render og-card.png")


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate 1200x630 Open Graph card PNG.")
    parser.add_argument("--out", default="web/wasm/og-card.png", help="Output PNG path")
    args = parser.parse_args()
    out_path = Path(args.out).resolve()
    out_path.parent.mkdir(parents=True, exist_ok=True)
    browser = find_browser()
    with tempfile.TemporaryDirectory() as td:
        html_path = Path(td) / "og-card.html"
        html_path.write_text(CARD_HTML, encoding="utf-8")
        cmd = [
            browser,
            "--headless=new",
            "--no-sandbox",
            "--disable-gpu",
            "--hide-scrollbars",
            "--force-device-scale-factor=1",
            "--window-size=1200,630",
            f"--screenshot={out_path}",
            html_path.as_uri(),
        ]
        subprocess.run(cmd, check=True, capture_output=True)
    if not out_path.is_file() or out_path.stat().st_size < 1000:
        raise RuntimeError(f"Failed to generate {out_path}")
    print(f"Generated {out_path} ({out_path.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
