#!/usr/bin/env python3
"""Generate the clean-room 1200x630 Open Graph social card into gitignored web/wasm/og-card.png."""
import argparse
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

BRAIN_SVG = """
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32" width="40" height="40">
  <defs>
    <linearGradient id="steelBlue" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0%" stop-color="#537596" />
      <stop offset="100%" stop-color="#3E5C78" />
    </linearGradient>
    <clipPath id="tileClip"><rect x="1" y="1" width="30" height="30" rx="7" /></clipPath>
  </defs>
  <g clip-path="url(#tileClip)">
    <rect x="1" y="1" width="15" height="30" fill="#F4F7FA" />
    <rect x="16" y="1" width="15" height="30" fill="url(#steelBlue)" />
    <path fill="url(#steelBlue)" d="M15.2 8.2C15.2 5.9 13.6 4.8 11.6 4.8 9.3 4.8 7.6 6.2 7.6 8.3 5.4 8.5 4.2 10.1 4.2 12.2 4.2 14.1 5.0 15.3 6.2 16.0 5.0 16.7 4.2 17.9 4.2 19.8 4.2 21.9 5.4 23.5 7.6 23.7 7.6 25.8 9.3 27.2 11.6 27.2 13.6 27.2 15.2 26.1 15.2 23.8V8.2Z" />
    <path fill="#FFFFFF" d="M16.8 8.2C16.8 5.9 18.4 4.8 20.4 4.8 22.7 4.8 24.4 6.2 24.4 8.3 26.6 8.5 27.8 10.1 27.8 12.2 27.8 14.1 27.0 15.3 25.8 16.0 27.0 16.7 27.8 17.9 27.8 19.8 27.8 21.9 26.6 23.5 24.4 23.7 24.4 25.8 22.7 27.2 20.4 27.2 18.4 27.2 16.8 26.1 16.8 23.8V8.2Z" />
  </g>
  <rect x="1.5" y="1.5" width="29" height="29" rx="6.5" fill="none" stroke="#94A3B8" stroke-opacity="0.4" stroke-width="1" />
</svg>
"""

CARD_HTML = f"""<!doctype html>
<html><head><meta charset="utf-8"><style>
* {{ box-sizing: border-box; margin: 0; padding: 0; }}
html, body {{
  width: 1200px; height: 630px; overflow: hidden;
  font-family: "Inter", "Segoe UI", "Liberation Sans", "DejaVu Sans", system-ui, -apple-system, sans-serif;
  color: #18202B;
  background:
    radial-gradient(900px 560px at 14% 8%, rgba(255,255,255,0.92), rgba(238,241,245,0) 70%),
    radial-gradient(640px 520px at 88% 92%, rgba(74,107,138,0.13), rgba(238,241,245,0) 70%),
    radial-gradient(circle, rgba(24,32,43,0.065) 1px, transparent 1px),
    #EEF1F5;
  background-size: 100% 100%, 100% 100%, 24px 24px, 100% 100%;
}}
.frame {{
  width: 100%; height: 100%; padding: 56px 64px;
  display: flex; align-items: center; justify-content: space-between; gap: 48px;
  position: relative;
}}
.left {{ flex: 1 1 auto; min-width: 0; display: flex; flex-direction: column; justify-content: center; }}
.eyebrow {{
  display: inline-flex; align-items: center; gap: 14px; align-self: flex-start;
  padding: 8px 18px 8px 10px; border-radius: 999px;
  background: rgba(255,255,255,0.88); border: 1px solid rgba(24,32,43,0.10);
  box-shadow: 0 2px 10px -4px rgba(15,23,42,0.12); margin-bottom: 24px;
}}
.eyebrow-text {{
  font-family: "DejaVu Sans Mono", "Liberation Mono", "Consolas", monospace;
  font-size: 17px; font-weight: 700; letter-spacing: -0.01em; color: #3B5874;
}}
h1 {{
  font-size: 60px; font-weight: 800; line-height: 1.04; letter-spacing: -0.03em;
  color: #18202B; margin-bottom: 14px;
}}
h1 .accent {{ color: #4A6B8A; }}
.sub {{
  font-size: 23px; font-weight: 500; line-height: 1.42; color: #424E60;
  max-width: 590px; margin-bottom: 32px;
}}
.chips {{ display: flex; flex-wrap: wrap; gap: 10px; }}
.chip {{
  display: inline-flex; align-items: center; gap: 8px;
  padding: 9px 15px; border-radius: 10px; background: #FFFFFF;
  border: 1px solid rgba(24,32,43,0.10); box-shadow: 0 2px 6px -2px rgba(15,23,42,0.08);
  font-size: 15px; font-weight: 700; color: #273444;
}}
.chip--accent {{ background: #4A6B8A; color: #FFFFFF; border-color: #3B5874; }}
.dot {{ width: 8px; height: 8px; border-radius: 50%; background: #1E7E4E; }}
.chip--accent .dot {{ background: #8EE4B5; }}
.visual {{ flex: 0 0 auto; display: flex; align-items: center; justify-content: center; }}
.book-card {{
  width: 368px; height: 404px; border-radius: 22px;
  background: linear-gradient(180deg, #FFFFFF 0%, #F5F8FB 68%);
  border: 1px solid rgba(24,32,43,0.13);
  box-shadow: inset 0 1px 0 rgba(255,255,255,0.95), 0 24px 48px -18px rgba(15,23,42,0.24), 0 4px 12px -4px rgba(15,23,42,0.08);
  padding: 16px; display: flex; gap: 12px;
}}
.page {{
  flex: 1; border-radius: 12px; background: #FFFFFF;
  border: 1px solid rgba(24,32,43,0.09); box-shadow: inset 0 1px 3px rgba(15,23,42,0.05);
  padding: 18px 15px; display: flex; flex-direction: column; justify-content: space-between;
}}
.page--ruled {{
  background-image: linear-gradient(to bottom, transparent 27px, rgba(74,107,138,0.10) 28px);
  background-size: 100% 28px;
}}
.spine {{ width: 8px; border-radius: 99px; background: linear-gradient(180deg, #DDE4EC, #CFD8E3, #DDE4EC); }}
.pg-tag {{
  font-family: "DejaVu Sans Mono", "Liberation Mono", "Consolas", monospace;
  font-size: 11px; font-weight: 700; text-transform: uppercase; letter-spacing: 0.06em; color: #616E82;
}}
.eq {{ font-size: 25px; font-weight: 800; color: #18202B; text-align: center; margin: 6px 0 10px; }}
.eq-ans {{
  margin: 0 auto; width: 96px; height: 66px; border-radius: 12px;
  border: 2px dashed rgba(74,107,138,0.38); background: rgba(231,238,245,0.45);
  display: flex; align-items: center; justify-content: center;
  font-size: 34px; font-weight: 800; color: #3B5874;
}}
.bar-row {{ display: flex; flex-direction: column; gap: 9px; }}
.bar-item {{ display: flex; align-items: center; gap: 8px; font-size: 12px; font-weight: 700; color: #334155; }}
.bar-rank {{ width: 22px; font-family: "DejaVu Sans Mono", "Consolas", monospace; color: #4A6B8A; }}
.bar-track {{ flex: 1; height: 10px; border-radius: 99px; background: #E7ECF2; overflow: hidden; }}
.bar-fill {{ height: 100%; border-radius: 99px; background: linear-gradient(90deg, #4A6B8A, #5F85AA); }}
.bar-fill--1 {{ background: linear-gradient(90deg, #1E7E4E, #2FA368); }}
.footer-strip {{
  position: absolute; left: 64px; bottom: 26px;
  font-family: "DejaVu Sans Mono", "Liberation Mono", "Consolas", monospace;
  font-size: 13px; color: #616E82;
}}
</style></head>
<body>
  <div class="frame">
    <div class="left">
      <div class="eyebrow">{BRAIN_SVG}<span class="eyebrow-text">brainage.grahamrust.me</span></div>
      <h1>Brain Age <span class="accent">Online</span></h1>
      <p class="sub">Play Brain Age in your browser with 2&ndash;16 player Calculation Battle. Bring your own USA Rev 1 ROM.</p>
      <div class="chips">
        <span class="chip chip--accent"><span class="dot"></span>2&ndash;16 Player Online</span>
        <span class="chip"><span class="dot"></span>Single-Player + Offline PWA</span>
        <span class="chip"><span class="dot"></span>100% Local ROM Processing</span>
      </div>
    </div>
    <div class="visual">
      <div class="book-card">
        <div class="page">
          <div class="pg-tag">CALC BATTLE</div>
          <div class="bar-row">
            <div class="bar-item"><span class="bar-rank">#1</span><div class="bar-track"><div class="bar-fill bar-fill--1" style="width:94%;"></div></div></div>
            <div class="bar-item"><span class="bar-rank">#2</span><div class="bar-track"><div class="bar-fill" style="width:81%;"></div></div></div>
            <div class="bar-item"><span class="bar-rank">#3</span><div class="bar-track"><div class="bar-fill" style="width:68%;"></div></div></div>
            <div class="bar-item"><span class="bar-rank">#4</span><div class="bar-track"><div class="bar-fill" style="width:52%;"></div></div></div>
          </div>
          <div class="pg-tag" style="color:#4A6B8A;">2&ndash;16 PLAYERS</div>
        </div>
        <div class="spine"></div>
        <div class="page page--ruled">
          <div class="pg-tag">WRITE ANSWER</div>
          <div>
            <div class="eq">8 + 7 = ?</div>
            <div class="eq-ans">15</div>
          </div>
          <div class="pg-tag" style="text-align:center;color:#1E7E4E;">BYOR &middot; LOCAL</div>
        </div>
      </div>
    </div>
    <div class="footer-strip">Clean-Room WebAssembly Port &middot; Desktop, Tablet &amp; Mobile Stylus</div>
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
