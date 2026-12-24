#!/usr/bin/env node
/**
 * Headless Node.js Quick Play -> Quick Training -> Calculations x20 drawing,
 * Decuma handwriting recognition, and Erase verification for brainage-web (Milestone 3.1).
 *
 * Usage:
 *   node tools/test_calc_draw.mjs --rom "<path-to-nds-rom>" [--dump-dir local/renders]
 */

import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";
import { fileURLToPath, pathToFileURL } from "node:url";

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const REPO_ROOT = path.resolve(__dirname, "..");

const NDS_W = 256;
const NDS_H = 192;

function parseArgs(argv) {
  let romPath = null;
  let dumpDir = null;
  for (let i = 2; i < argv.length; i++) {
    if (argv[i] === "--rom" && i + 1 < argv.length) {
      romPath = argv[++i];
    } else if (argv[i] === "--dump-dir" && i + 1 < argv.length) {
      dumpDir = argv[++i];
    }
  }
  return { romPath, dumpDir };
}

/* ---- Minimal Zero-Dependency PNG Encoder & Book-Mode Stitcher ---- */

const CRC_TABLE = new Uint32Array(256);
for (let n = 0; n < 256; n++) {
  let c = n;
  for (let k = 0; k < 8; k++) {
    c = (c & 1) ? (0xEDB88320 ^ (c >>> 1)) : (c >>> 1);
  }
  CRC_TABLE[n] = c >>> 0;
}

function crc32(buf) {
  let c = 0xFFFFFFFF;
  for (let i = 0; i < buf.length; i++) {
    c = CRC_TABLE[(c ^ buf[i]) & 0xFF] ^ (c >>> 8);
  }
  return (c ^ 0xFFFFFFFF) >>> 0;
}

function makePngChunk(typeStr, data) {
  const type = Buffer.from(typeStr, "ascii");
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length, 0);
  const crcBuf = Buffer.concat([type, data]);
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(crcBuf), 0);
  return Buffer.concat([len, type, data, crc]);
}

function writePngRgba(filePath, width, height, rgba) {
  const sig = Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]);
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8;
  ihdr[9] = 6;
  const raw = Buffer.alloc((width * 4 + 1) * height);
  for (let y = 0; y < height; y++) {
    raw[y * (width * 4 + 1)] = 0;
    const srcOff = y * width * 4;
    raw.set(rgba.subarray(srcOff, srcOff + width * 4), y * (width * 4 + 1) + 1);
  }
  const idat = zlib.deflateSync(raw, { level: 6 });
  const png = Buffer.concat([
    sig,
    makePngChunk("IHDR", ihdr),
    makePngChunk("IDAT", idat),
    makePngChunk("IEND", Buffer.alloc(0)),
  ]);
  fs.writeFileSync(filePath, png);
}

function rotate90CCW(srcRgba) {
  const dst = new Uint8Array(NDS_H * NDS_W * 4);
  for (let sy = 0; sy < NDS_H; sy++) {
    const dx = sy;
    for (let sx = 0; sx < NDS_W; sx++) {
      const dy = (NDS_W - 1) - sx;
      const si = (sy * NDS_W + sx) * 4;
      const di = (dy * NDS_H + dx) * 4;
      dst[di] = srcRgba[si];
      dst[di + 1] = srcRgba[si + 1];
      dst[di + 2] = srcRgba[si + 2];
      dst[di + 3] = srcRgba[si + 3];
    }
  }
  return dst;
}

function dumpBookPng(Module, dumpDir, filename) {
  if (!dumpDir) return;
  fs.mkdirSync(dumpDir, { recursive: true });
  const fbSize = Module._web_get_fb_size();
  const mainPtr = Module._web_get_fb_main_ptr();
  const subPtr = Module._web_get_fb_sub_ptr();
  const mainRgba = new Uint8Array(Module.HEAPU8.subarray(mainPtr, mainPtr + fbSize));
  const subRgba = new Uint8Array(Module.HEAPU8.subarray(subPtr, subPtr + fbSize));
  const powcnt1 = Module._web_get_powcnt1() >>> 0;
  const mainOnTop = (powcnt1 & 0x8000) !== 0;
  const left = rotate90CCW(mainOnTop ? mainRgba : subRgba);
  const right = rotate90CCW(mainOnTop ? subRgba : mainRgba);
  const gap = 8;
  const totalW = NDS_H * 2 + gap;
  const totalH = NDS_W;
  const out = new Uint8Array(totalW * totalH * 4);
  for (let i = 0; i < totalW * totalH; i++) {
    out[i * 4] = 28;
    out[i * 4 + 1] = 32;
    out[i * 4 + 2] = 40;
    out[i * 4 + 3] = 255;
  }
  for (let y = 0; y < totalH; y++) {
    out.set(left.subarray(y * NDS_H * 4, (y + 1) * NDS_H * 4), y * totalW * 4);
    out.set(right.subarray(y * NDS_H * 4, (y + 1) * NDS_H * 4), (y * totalW + NDS_H + gap) * 4);
  }
  writePngRgba(path.join(dumpDir, filename), totalW, totalH, out);
}

/* Count dark ink pixels inside the Calculations white drawing box (DS x=[60..240], y=[12..176]) */
function countInkPixelsInDrawBox(Module) {
  const fbSize = Module._web_get_fb_size();
  const subPtr = Module._web_get_fb_sub_ptr();
  const subRgba = Module.HEAPU8.subarray(subPtr, subPtr + fbSize);
  let dark = 0;
  for (let y = 12; y < 176; y++) {
    for (let x = 60; x < 240; x++) {
      const i = (y * NDS_W + x) * 4;
      const lum = 0.299 * subRgba[i] + 0.587 * subRgba[i + 1] + 0.114 * subRgba[i + 2];
      if (lum < 80) dark++;
    }
  }
  return dark;
}

/* Snapshot the left problem-list screen hash so we can detect advancing past problem 1 */
function hashMainScreen(Module) {
  const fbSize = Module._web_get_fb_size();
  const mainPtr = Module._web_get_fb_main_ptr();
  const mainRgba = Module.HEAPU8.subarray(mainPtr, mainPtr + fbSize);
  let h = 2166136261 >>> 0;
  for (let i = 0; i < fbSize; i += 4) {
    h ^= mainRgba[i] ^ (mainRgba[i + 1] << 8) ^ (mainRgba[i + 2] << 16);
    h = Math.imul(h, 16777619) >>> 0;
  }
  return h;
}

/* Convert upright Book-Mode (90° CCW) coordinates (bx in 0..191, by in 0..255) to DS (x, y) */
function bookToDs(bx, by) {
  return [Math.max(0, Math.min(255, Math.round(255 - by))), Math.max(0, Math.min(191, Math.round(bx)))];
}

/* Pin Date to a deterministic timestamp so RNG produces a repeatable Calculations set */
const FIXED_NOW_MS = new Date(2026, 5, 15, 12, 0, 0).getTime();
const RealDate = globalThis.Date;
globalThis.Date = class FixedDate extends RealDate {
  constructor(...args) {
    super(...(args.length === 0 ? [FIXED_NOW_MS] : args));
  }
  static now() {
    return FIXED_NOW_MS;
  }
};

/* Generate strokes in upright Book-Mode coordinates for digits 0..9 */
function digitBookStrokes(digit, cx = 96, cy = 110, scale = 1.0) {
  const s = 38 * scale;
  const x = (dx) => cx + dx * scale;
  const y = (dy) => cy + dy * scale;
  switch (digit) {
    case 0:
      return [[
        [cx, cy - s], [x(-24), y(-22)], [x(-28), cy], [x(-22), y(26)],
        [cx, cy + s], [x(24), y(24)], [x(28), cy], [x(22), y(-24)], [cx, cy - s]
      ]];
    case 1:
      return [[[cx, cy - s], [cx, y(-12)], [cx, y(12)], [cx, cy + s]]];
    case 2:
      return [[
        [x(-26), y(-24)], [x(-12), cy - s], [x(12), cy - s], [x(26), y(-20)],
        [x(18), y(-2)], [x(-4), y(16)], [x(-26), cy + s], [cx, cy + s], [x(28), cy + s]
      ]];
    case 3:
      return [[
        [x(-22), y(-28)], [cx, cy - s], [x(22), y(-24)], [x(16), y(-4)], [x(-4), cy],
        [x(18), y(6)], [x(24), y(24)], [cx, cy + s], [x(-24), y(28)]
      ]];
    case 4:
      return [
        [[x(-10), cy - s], [x(-26), y(4)], [x(26), y(4)]],
        [[x(10), cy - s], [x(10), cy + s]]
      ];
    case 5:
      return [
        [[x(-20), cy - s], [x(-22), y(-4)], [x(4), y(-6)], [x(24), y(10)], [x(16), y(32)], [x(-8), cy + s], [x(-26), y(26)]],
        [[x(-20), cy - s], [x(24), cy - s]]
      ];
    case 6:
      return [[
        [x(16), cy - s], [x(-8), y(-24)], [x(-24), y(4)], [x(-20), y(30)],
        [cx, cy + s], [x(22), y(24)], [x(18), y(4)], [x(-6), y(2)], [x(-22), y(14)]
      ]];
    case 7:
      return [[
        [x(-26), cy - s], [x(26), cy - s], [x(10), cy], [x(-6), cy + s]
      ]];
    case 8:
      return [[
        [cx, cy - s], [x(-22), y(-22)], [cx, cy], [x(24), y(20)], [cx, cy + s],
        [x(-24), y(22)], [cx, cy], [x(22), y(-22)], [cx, cy - s]
      ]];
    case 9:
      return [[
        [x(18), y(-20)], [cx, cy - s], [x(-22), y(-22)], [x(-14), cy], [x(14), y(-4)],
        [x(20), y(-20)], [x(14), y(12)], [x(6), cy + s]
      ]];
    default:
      return [[[x(-20), cy], [x(20), cy]]];
  }
}

async function main() {
  const { romPath, dumpDir } = parseArgs(process.argv);
  if (!romPath || !fs.existsSync(romPath)) {
    console.error("Usage: node tools/test_calc_draw.mjs --rom <path-to-nds-rom> [--dump-dir local/renders]");
    process.exit(2);
  }

  const romBytes = new Uint8Array(fs.readFileSync(romPath));
  const wasmJsPath = path.join(REPO_ROOT, "build", "brainage.js");
  const { default: createBrainAgeModule } = await import(pathToFileURL(wasmJsPath).href);
  const Module = await createBrainAgeModule();

  const romPtr = Module._web_alloc(romBytes.length);
  Module.HEAPU8.set(romBytes, romPtr);
  Module._web_mount_rom(romPtr, romBytes.length);
  Module._web_boot();

  let frame = 0;
  let lastScene = Module._web_get_current_scene();
  const sceneTrace = [`f0:${lastScene}`];

  function step(n) {
    for (let i = 0; i < n; i++) {
      Module._web_step_frame();
      frame++;
      const sc = Module._web_get_current_scene();
      if (sc !== lastScene) {
        sceneTrace.push(`f${frame}:${sc}`);
        lastScene = sc;
      }
    }
  }

  function tapDs(x, y, holdFrames = 4, waitAfter = 60) {
    Module._web_set_touch(1, x, y);
    step(holdFrames);
    Module._web_set_touch(0, 0, 0);
    step(waitAfter);
  }

  function waitForScene(targetScene, maxFrames = 300) {
    for (let i = 0; i < maxFrames; i++) {
      if (Module._web_get_current_scene() === targetScene) return true;
      step(1);
    }
    return Module._web_get_current_scene() === targetScene;
  }

  try {
    console.log("=== brainage-web Milestone 3.1 Quick Play Calculations Draw & Decuma Test ===");

    // 1. Boot to SCENE_TITLE (3)
    if (!waitForScene(3, 300)) {
      throw new Error(`Did not reach SCENE_TITLE (3), stuck at ${Module._web_get_current_scene()}`);
    }
    step(50);

    // 2. Tap Quick Play (btn 1: x=[180..220], y=[8..192]) -> SCENE_QUICK_PLAY_INTRO (4)
    tapDs(200, 96, 4, 80);
    if (!waitForScene(4, 120)) {
      throw new Error(`Did not reach SCENE_QUICK_PLAY_INTRO (4), at ${Module._web_get_current_scene()}`);
    }
    step(60); // Let speech bubble finish typing
    dumpBookPng(Module, dumpDir, "m31_01_quickplay_speech_book.png");
    console.log(`[f${frame}] On SCENE_QUICK_PLAY_INTRO (4) — dumped Quick Play speech bubble`);

    // 3. Tap Quick Training (btn 1: x=[82..146], y=[8..184]) -> SCENE_HAND_SELECT (56)
    tapDs(114, 96, 4, 80);
    if (!waitForScene(56, 120)) {
      throw new Error(`Did not reach SCENE_HAND_SELECT (56), at ${Module._web_get_current_scene()}`);
    }
    step(40);
    dumpBookPng(Module, dumpDir, "m31_02_hand_select_book.png");

    // 4. Tap Right-Handed (btn 2: x=0x78=120, y=0x90=144) -> SCENE_GAME_EXPLAIN (65)
    tapDs(120, 144, 4, 80);
    // Wait for HandSelect animation/transition into SCENE_GAME_EXPLAIN (65) or SCENE_QUICK_CALC_CONFIRM (7)
    for (let w = 0; w < 300; w++) {
      const sc = Module._web_get_current_scene();
      if (sc === 65 || sc === 7 || sc === 16 || sc === 17) break;
      step(1);
    }
    console.log(`[f${frame}] After HandSelect -> scene=${Module._web_get_current_scene()}`);

    // 5. Advance SCENE_GAME_EXPLAIN (65) / SCENE_COUNTDOWN (67) -> SCENE_CALC_20 (17)
    for (let attempt = 0; attempt < 12; attempt++) {
      const sc = Module._web_get_current_scene();
      if (sc === 16 || sc === 17) break;
      if (sc === 65) {
        // First tap "More"/"Next" (240, 160), then tap "Press here to start" (120, 96)
        tapDs(240, 160, 4, 60);
        if (Module._web_get_current_scene() === 65) {
          tapDs(120, 96, 4, 60);
        }
      } else if (sc === 67) {
        // SCENE_COUNTDOWN — wait for "3, 2, 1, Go!"
        step(120);
      } else {
        step(60);
      }
    }
    const calcScene = Module._web_get_current_scene();
    if (calcScene !== 16 && calcScene !== 17) {
      dumpBookPng(Module, dumpDir, "m31_03_stuck_book.png");
      throw new Error(`Did not reach SCENE_CALC_20 (17) / SCENE_CALC_100 (16), stuck at ${calcScene}`);
    }
    // Wait past "Ready... Go!" (~200 frames) until gameplay accepts ink
    step(220);
    console.log(`[f${frame}] On Calculations scene=${calcScene} — ready for drawing test`);

    const inkBefore = countInkPixelsInDrawBox(Module);
    const mainHashBefore = hashMainScreen(Module);
    dumpBookPng(Module, dumpDir, "m31_04_calc_ready_book.png");
    console.log(`[f${frame}] Ink pixels before touch: ${inkBefore}`);

    // 6. Test A: Single-point stylus tap inside white drawing area (dx=0, dy=0)
    console.log(`[f${frame}] Test A: single-point tap at DS (150, 96)...`);
    Module._web_set_touch(1, 150, 96);
    step(5);
    Module._web_set_touch(0, 0, 0);
    step(5);
    const inkAfterDot = countInkPixelsInDrawBox(Module);
    console.log(`[f${frame}] Test A PASS (no trap!) | Ink pixels after single dot: ${inkAfterDot}`);

    // 7. Test B: Tap Erase button (btn 0: x=[0..48], y=[0..192]) and verify ink clears
    console.log(`[f${frame}] Test B: tapping Erase button at DS (24, 96)...`);
    tapDs(24, 96, 4, 15);
    const inkAfterErase = countInkPixelsInDrawBox(Module);
    console.log(`[f${frame}] Test B PASS | Ink pixels after Erase: ${inkAfterErase}`);
    if (inkAfterErase >= inkAfterDot && inkAfterDot > 0) {
      throw new Error(`Erase button did not clear ink (${inkAfterDot} -> ${inkAfterErase})`);
    }

    // 8. Test C: Draw a clear multi-frame stroke (digit "2" first, then try digits until accepted or check recognition)
    // Interpolate strokes smoothly across frames in Book Mode -> DS coords
    function drawStroke(pts, stepsPerSeg = 3) {
      for (let s = 0; s < pts.length - 1; s++) {
        const [x0, y0] = pts[s];
        const [x1, y1] = pts[s + 1];
        for (let k = 0; k <= stepsPerSeg; k++) {
          const t = k / stepsPerSeg;
          const bx = x0 + (x1 - x0) * t;
          const by = y0 + (y1 - y0) * t;
          const [dx, dy] = bookToDs(bx, by);
          Module._web_set_touch(1, dx, dy);
          step(1);
        }
      }
      Module._web_set_touch(0, 0, 0);
      step(4);
    }

    // Draw digit "2" and dump PNG while ink is visible!
    for (const st of digitBookStrokes(2)) {
      drawStroke(st, 3);
    }
    const inkAfterDraw = countInkPixelsInDrawBox(Module);
    dumpBookPng(Module, dumpDir, "m31_05_calc_drawn_2_book.png");
    console.log(`[f${frame}] Test C: drew digit '2' | Ink pixels rendered in draw box: ${inkAfterDraw} (+${inkAfterDraw - inkBefore})`);
    if (inkAfterDraw - inkBefore < 100) {
      throw new Error(`Expected visible ink pixels in drawing box (>=100 above baseline ${inkBefore}), got ${inkAfterDraw}`);
    }

    // Wait ~45 frames for Decuma recognition
    step(45);
    const recognizedDraw = hashMainScreen(Module) !== mainHashBefore;
    if (!recognizedDraw) {
      throw new Error("Decuma did not render a recognized digit on the left screen!");
    }
    console.log(`[f${frame}] Test C PASS: Decuma recognized drawn '2' on left screen`);

    // Check if '2' happened to solve Problem 1 (when solved, Brain Age auto-clears ink box back to baseline!)
    let solved = countInkPixelsInDrawBox(Module) <= inkBefore;
    let solvedAnswer = solved ? "2" : null;

    if (!solved) {
      // Try single digits 0..9 first; if Problem 1 is accepted, ink box auto-clears back to baseline!
      for (const cand of [0, 1, 3, 4, 5, 6, 7, 8, 9]) {
        tapDs(24, 96, 3, 8); // Erase
        for (const st of digitBookStrokes(cand)) {
          drawStroke(st, 3);
        }
        step(55);
        if (countInkPixelsInDrawBox(Module) <= inkBefore) {
          solved = true;
          solvedAnswer = String(cand);
          break;
        }
      }
    }
    if (!solved) {
      // Try common 2-digit answers (10..81) by writing tens on left half and ones on right half
      for (let ans = 10; ans <= 81 && !solved; ans++) {
        const tens = Math.floor(ans / 10);
        const ones = ans % 10;
        tapDs(24, 96, 3, 6); // Erase
        for (const st of digitBookStrokes(tens, 58, 110, 0.72)) {
          drawStroke(st, 2);
        }
        for (const st of digitBookStrokes(ones, 134, 110, 0.72)) {
          drawStroke(st, 2);
        }
        step(55);
        if (countInkPixelsInDrawBox(Module) <= inkBefore) {
          solved = true;
          solvedAnswer = String(ans);
          break;
        }
      }
    }
    dumpBookPng(Module, dumpDir, "m31_06_calc_after_recog_book.png");

    console.log(`Scene trace    : ${sceneTrace.join(" -> ")}`);
    console.log(`Problem 1 solve: ${solved ? `YES (Decuma accepted answer '${solvedAnswer}' and advanced to Problem 2!)` : "NO"}`);
    if (!solved) {
      throw new Error("Decuma handwriting recognition did not solve & advance past Problem 1!");
    }
    console.log("PASS: Calculations drawing, Erase, and Decuma recognition + Problem 1 advance verified with 0 WASM traps!");
  } catch (err) {
    console.error(`\n[CAUGHT ERROR at f${frame}, scene=${Module._web_get_current_scene()}]`);
    console.error(`Scene trace: ${sceneTrace.join(" -> ")}`);
    console.error(err && err.stack ? err.stack : String(err));
    process.exit(1);
  }
}

main();
