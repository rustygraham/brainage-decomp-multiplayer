# brainage-web Browser BYOR Shell

Zero-copyrighted-asset browser shell for `brainage-web`.

## Quick Start

1. Build `brainage.js` + `brainage.wasm` and copy into `web/wasm/` (gitignored):
   ```powershell
   python tools/build_wasm.py --jobs 16 --copy-web
   ```
2. Launch the local dev server:
   ```powershell
   python tools/serve_web.py --port 8080
   ```
3. Open `http://localhost:8080` and drop your legally obtained *Brain Age* (USA Rev 1) `.nds` ROM into the drop zone. Your ROM is verified locally via Web Crypto SHA-256 and cached in browser IndexedDB (never uploaded).
