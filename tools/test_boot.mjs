#!/usr/bin/env node
/**
 * Headless Node.js visual + interactive boot verification for brainage-web (Milestone 2).
 *
 * Usage:
 *   node tools/test_boot.mjs --rom "<path-to-nds-rom>" [--dump-dir local/renders] [--frames 420]
 */

import crypto from "node:crypto";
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
  let frames = 420;
  let tapX = 128;
  let tapY = 96;
  for (let i = 2; i < argv.length; i++) {
    if (argv[i] === "--rom" && i + 1 < argv.length) {
      romPath = argv[++i];
    } else if (argv[i] === "--dump-dir" && i + 1 < argv.length) {
      dumpDir = argv[++i];
    } else if (argv[i] === "--frames" && i + 1 < argv.length) {
      frames = parseInt(argv[++i], 10);
    } else if (argv[i] === "--tap-x" && i + 1 < argv.length) {
      tapX = parseInt(argv[++i], 10);
    } else if (argv[i] === "--tap-y" && i + 1 < argv.length) {
      tapY = parseInt(argv[++i], 10);
    }
  }
  return { romPath, dumpDir, frames, tapX, tapY };
}

/* ---- Minimal Zero-Dependency PNG Encoder ---- */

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

function pngChunk(type, data) {
  const typeBuf = Buffer.from(type, "ascii");
  const lenBuf = Buffer.alloc(4);
  lenBuf.writeUInt32BE(data.length, 0);
  const crcInput = Buffer.concat([typeBuf, data]);
  const crcBuf = Buffer.alloc(4);
  crcBuf.writeUInt32BE(crc32(crcInput), 0);
  return Buffer.concat([lenBuf, typeBuf, data, crcBuf]);
}

function writePngRgba(outPath, width, height, rgba) {
  const sig = Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]);
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8; // bit depth
  ihdr[9] = 6; // RGBA
  ihdr[10] = 0;
  ihdr[11] = 0;
  ihdr[12] = 0;

  const stride = width * 4;
  const raw = Buffer.alloc((stride + 1) * height);
  for (let y = 0; y < height; y++) {
    raw[y * (stride + 1)] = 0; // filter None
    Buffer.from(rgba.buffer, rgba.byteOffset + y * stride, stride).copy(
      raw,
      y * (stride + 1) + 1
    );
  }
  const idat = zlib.deflateSync(raw, { level: 6 });
  const png = Buffer.concat([
    sig,
    pngChunk("IHDR", ihdr),
    pngChunk("IDAT", idat),
    pngChunk("IEND", Buffer.alloc(0)),
  ]);
  fs.writeFileSync(outPath, png);
}

/* ---- Book-Mode 90° CCW Stitcher & Visual Metrics ---- */

function rotateCcw(rgba) {
  // 256x192 -> 192x256: (sx, sy) -> (dx = sy, dy = 255 - sx)
  const out = new Uint8Array(NDS_H * NDS_W * 4);
  for (let sy = 0; sy < NDS_H; sy++) {
    for (let sx = 0; sx < NDS_W; sx++) {
      const si = (sy * NDS_W + sx) * 4;
      const dx = sy;
      const dy = 255 - sx;
      const di = (dy * NDS_H + dx) * 4;
      out[di + 0] = rgba[si + 0];
      out[di + 1] = rgba[si + 1];
      out[di + 2] = rgba[si + 2];
      out[di + 3] = 255;
    }
  }
  return out;
}

function stitchBookMode(topRgba, botRgba) {
  const left = rotateCcw(topRgba);
  const right = rotateCcw(botRgba);
  const gap = 8;
  const totalW = NDS_H * 2 + gap;
  const totalH = NDS_W;
  const out = new Uint8Array(totalW * totalH * 4);
  // Dark hinge divider
  for (let i = 0; i < totalW * totalH; i++) {
    out[i * 4 + 0] = 24;
    out[i * 4 + 1] = 28;
    out[i * 4 + 2] = 36;
    out[i * 4 + 3] = 255;
  }
  for (let y = 0; y < totalH; y++) {
    out.set(left.subarray(y * NDS_H * 4, (y + 1) * NDS_H * 4), (y * totalW) * 4);
    out.set(
      right.subarray(y * NDS_H * 4, (y + 1) * NDS_H * 4),
      (y * totalW + NDS_H + gap) * 4
    );
  }
  return { width: totalW, height: totalH, rgba: out };
}

function computeVisualStats(rgba) {
  const total = rgba.length / 4;
  let nonBlack = 0;
  let nonWhite = 0;
  let lumSum = 0;
  const colors = new Set();
  for (let i = 0; i < rgba.length; i += 4) {
    const r = rgba[i];
    const g = rgba[i + 1];
    const b = rgba[i + 2];
    if (r > 4 || g > 4 || b > 4) nonBlack++;
    if (r < 251 || g < 251 || b < 251) nonWhite++;
    lumSum += 0.299 * r + 0.587 * g + 0.114 * b;
    colors.add((r << 16) | (g << 8) | b);
  }
  return {
    nonBlackPct: ((nonBlack * 100) / total).toFixed(1),
    nonWhitePct: ((nonWhite * 100) / total).toFixed(1),
    uniqueColors: colors.size,
    avgLum: (lumSum / total).toFixed(1),
  };
}

function countNonZero(heapU8, ptr, size) {
  let nz = 0;
  for (let i = 0; i < size; i++) {
    if (heapU8[ptr + i] !== 0) nz++;
  }
  return nz;
}

const SCENE_NAMES = {
  0: "SCENE_NONE",
  1: "SCENE_LOGO_NINTENDO",
  2: "SCENE_LOGO_COPYRIGHT",
  3: "SCENE_TITLE",
  4: "SCENE_QUICK_PLAY_INTRO",
  8: "SCENE_WIRELESS_MENU",
  25: "SCENE_PROFILE_SELECT",
  54: "SCENE_TIME_CONFIRM",
  56: "SCENE_HAND_SELECT",
  87: "SCENE_NEW_PROFILE_INTRO",
  121: "SCENE_LOGO_CAUTION",
};

function fmtScene(id) {
  return SCENE_NAMES[id] ? `${id} (${SCENE_NAMES[id]})` : `${id}`;
}

function captureSnapshot(Module, dumpDir, tag, frame) {
  const fbSize = Module._web_get_fb_size();
  const mainPtr = Module._web_get_fb_main_ptr();
  const subPtr = Module._web_get_fb_sub_ptr();
  const mainRgba = new Uint8Array(Module.HEAPU8.subarray(mainPtr, mainPtr + fbSize));
  const subRgba = new Uint8Array(Module.HEAPU8.subarray(subPtr, subPtr + fbSize));
  const powcnt1 = Module._web_get_powcnt1() >>> 0;
  const mainOnTop = (powcnt1 & 0x8000) !== 0;

  const mainStats = computeVisualStats(mainRgba);
  const subStats = computeVisualStats(subRgba);
  const scene = Module._web_get_current_scene();

  console.log(
    `[Snap f${frame} ${tag}] scene=${fmtScene(scene)} | ` +
      `Main(nonBlk=${mainStats.nonBlackPct}%, nonWht=${mainStats.nonWhitePct}%, colors=${mainStats.uniqueColors}, lum=${mainStats.avgLum}) | ` +
      `Sub(nonBlk=${subStats.nonBlackPct}%, nonWht=${subStats.nonWhitePct}%, colors=${subStats.uniqueColors}, lum=${subStats.avgLum})`
  );

  if (dumpDir) {
    fs.mkdirSync(dumpDir, { recursive: true });
    writePngRgba(path.join(dumpDir, `${tag}_f${frame}_main.png`), NDS_W, NDS_H, mainRgba);
    writePngRgba(path.join(dumpDir, `${tag}_f${frame}_sub.png`), NDS_W, NDS_H, subRgba);
    const book = stitchBookMode(mainOnTop ? mainRgba : subRgba, mainOnTop ? subRgba : mainRgba);
    writePngRgba(
      path.join(dumpDir, `${tag}_f${frame}_book.png`),
      book.width,
      book.height,
      book.rgba
    );
  }
  return { mainStats, subStats, scene, mainRgba };
}

async function main() {
  const { romPath, dumpDir, frames, tapX, tapY } = parseArgs(process.argv);
  if (!romPath) {
    console.error(
      "Usage: node tools/test_boot.mjs --rom <path-to-nds-rom> [--dump-dir local/renders] [--frames 420]"
    );
    process.exit(2);
  }

  const resolvedRom = path.resolve(romPath);
  if (!fs.existsSync(resolvedRom)) {
    console.error(`ERROR: ROM file not found: ${resolvedRom}`);
    process.exit(1);
  }

  const romBytes = fs.readFileSync(resolvedRom);
  const sha256 = crypto.createHash("sha256").update(romBytes).digest("hex");

  const manifestPath = path.join(REPO_ROOT, "assets", "nitrofs_manifest.json");
  const manifest = JSON.parse(fs.readFileSync(manifestPath, "utf8"));
  const expectedSha =
    manifest.rom_sha256 ||
    manifest.source_rom_sha256 ||
    "ac83193346fdca6ea449a6cb60bbe44d327eeb66f2d619d9b1bf8f73600faf5e";
  const expectedFiles = Array.isArray(manifest.files) ? manifest.files.length : 572;

  console.log("=== brainage-web Milestone 2 Visual & Interactive Boot Verification ===");
  console.log(`ROM size       : ${romBytes.length.toLocaleString()} bytes`);
  console.log(`ROM SHA-256    : ${sha256}`);
  console.log(
    `Manifest match : ${sha256 === expectedSha ? "PASS (exact USA Rev 1)" : "MISMATCH (continuing anyway)"}`
  );

  const modulePath = path.join(REPO_ROOT, "build", "brainage.js");
  const wasmPath = path.join(REPO_ROOT, "build", "brainage.wasm");
  if (!fs.existsSync(modulePath) || !fs.existsSync(wasmPath)) {
    console.error("ERROR: build/brainage.{js,wasm} missing. Run `python tools/build_wasm.py` first.");
    process.exit(1);
  }

  const { default: createBrainAgeModule } = await import(pathToFileURL(modulePath).href);
  const wasmBinary = fs.readFileSync(wasmPath);
  const Module = await createBrainAgeModule({ wasmBinary });

  const romPtr = Module._web_alloc(romBytes.length);
  if (!romPtr) throw new Error("web_alloc failed");
  Module.HEAPU8.set(romBytes, romPtr);

  const mountedFiles = Module._web_mount_rom(romPtr, romBytes.length);
  console.log(`NitroFS mount  : ${mountedFiles} FAT entries (manifest expects ${expectedFiles})`);
  if (mountedFiles <= 0) throw new Error(`web_mount_rom failed: ${mountedFiles}`);

  const t0 = performance.now();
  const bootRc = Module._web_boot();
  const bootMs = performance.now() - t0;

  let prevScene = Module._web_get_current_scene();
  const transitions = [{ frame: 0, scene: prevScene }];
  console.log(
    `web_boot()     : rc=${bootRc} in ${bootMs.toFixed(1)} ms | initial scene=${fmtScene(prevScene)}`
  );

  const resolvedDump = dumpDir ? path.resolve(dumpDir) : null;
  const snaps = {};

  const tLoop = performance.now();
  for (let f = 1; f <= frames; f++) {
    // Automated touch tap on Title Screen at frame 225..228 + a second tap at frame 260..263
    if (f >= 225 && f <= 228) {
      Module._web_set_touch(1, tapX, tapY);
    } else if (f === 229) {
      Module._web_set_touch(0, tapX, tapY);
    } else if (f >= 260 && f <= 263) {
      Module._web_set_touch(1, 128, 96);
    } else if (f === 264) {
      Module._web_set_touch(0, 128, 96);
    }

    Module._web_step_frame();
    const cur = Module._web_get_current_scene();
    if (cur !== prevScene) {
      transitions.push({ frame: f, scene: cur });
      prevScene = cur;
    }

    if (f === 25) snaps.caution = captureSnapshot(Module, resolvedDump, "01_caution", f);
    if (f === 100) snaps.nintendo = captureSnapshot(Module, resolvedDump, "02_nintendo", f);
    if (f === 195) snaps.titleA = captureSnapshot(Module, resolvedDump, "03_title_a", f);
    if (f === 220) snaps.title = captureSnapshot(Module, resolvedDump, "03_title", f);
    if (f === 295 && frames >= 420) {
      snaps.animA = captureSnapshot(Module, resolvedDump, "04_anim_a", f);
    }
    if (f === frames && frames > 220) {
      snaps.postTap = captureSnapshot(Module, resolvedDump, "04_post_tap", f);
    }

    if (Module._web_was_terminated()) {
      console.error(`ERROR: OS_Terminate() called at frame ${f} (scene=${fmtScene(cur)})!`);
      process.exit(1);
    }
  }
  const loopMs = performance.now() - tLoop;

  const dispcntMain = Module._web_get_dispcnt_main() >>> 0;
  const dispcntSub = Module._web_get_dispcnt_sub() >>> 0;
  const fsOpens = Module._web_get_fs_open_count() >>> 0;
  const vramNz = countNonZero(Module.HEAPU8, Module._web_get_vram_ptr(), Module._web_get_vram_size());
  const palNz = countNonZero(Module.HEAPU8, Module._web_get_pal_ptr(), Module._web_get_pal_size());
  const oamNz = countNonZero(Module.HEAPU8, Module._web_get_oam_ptr(), Module._web_get_oam_size());

  console.log(
    `Stepped frames : ${frames} frames in ${loopMs.toFixed(1)} ms (${(loopMs / frames).toFixed(2)} ms/frame)`
  );
  console.log(
    `Scene trace    : ${transitions.map((t) => `f${t.frame}:${fmtScene(t.scene)}`).join(" -> ")}`
  );
  console.log(`REG_DISPCNT    : 0x${dispcntMain.toString(16).padStart(8, "0")}`);
  console.log(`REG_DISPCNT_SUB: 0x${dispcntSub.toString(16).padStart(8, "0")}`);
  console.log(`FS_OpenFile    : ${fsOpens} opens`);
  console.log(`VRAM / PAL / OAM non-zero: ${vramNz.toLocaleString()} / ${palNz.toLocaleString()} / ${oamNz.toLocaleString()} B`);
  if (resolvedDump) {
    console.log(`Saved PNGs to  : ${resolvedDump}`);
  }

  if (snaps.animA && snaps.postTap) {
    let diff3dDialog = 0;
    let diff3dTitle = 0;
    const a = snaps.animA.mainRgba;
    const b = snaps.postTap.mainRgba;
    /* Book-mode lower-left 3D head region: DS Main x in [0..115], y in [0..100] */
    for (let sy = 0; sy < 100; sy++) {
      for (let sx = 0; sx < 115; sx++) {
        const i = (sy * NDS_W + sx) * 4;
        if (a[i] !== b[i] || a[i + 1] !== b[i + 1] || a[i + 2] !== b[i + 2]) {
          diff3dDialog++;
        }
      }
    }
    if (snaps.titleA && snaps.title) {
      const ta = snaps.titleA.mainRgba;
      const tb = snaps.title.mainRgba;
      /* Title screen lower-center 3D head region: DS Main x in [10..130], y in [40..155] */
      for (let sy = 40; sy < 155; sy++) {
        for (let sx = 10; sx < 130; sx++) {
          const i = (sy * NDS_W + sx) * 4;
          if (ta[i] !== tb[i] || ta[i + 1] !== tb[i + 1] || ta[i + 2] !== tb[i + 2]) {
            diff3dTitle++;
          }
        }
      }
    }
    console.log(
      `3D Head Check  : Title colors=${snaps.title ? snaps.title.mainStats.uniqueColors : 0} (anim f195->f220=${diff3dTitle} px), ` +
        `Dialog colors=${snaps.postTap.mainStats.uniqueColors} (anim f295->f${frames}=${diff3dDialog} px)`
    );
    if ((diff3dDialog < 100 && diff3dTitle < 100) || snaps.postTap.mainStats.uniqueColors < 200) {
      console.error("FAIL: Expected lit, animating 3D Dr. Kawashima head on Main BG0.");
      process.exit(1);
    }
  }

  if (fsOpens === 0 || vramNz === 0 || palNz === 0) {
    console.error("FAIL: Expected real NitroFS reads and non-zero VRAM/Palette writes.");
    process.exit(1);
  }
  console.log(`PASS: Headless ${frames}-frame visual + interactive boot verification succeeded with 0 WASM traps!`);
}

main().catch((err) => {
  console.error("BOOT TEST FAILED:", err);
  process.exit(1);
});
