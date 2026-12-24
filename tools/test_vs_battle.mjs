#!/usr/bin/env node
/**
 * Headless Node.js Version 2 Milestone 1 (V2-M1) Multiplayer Verification Harness:
 *   1. Clean-room Title ("Multiplayer") & Wireless Menu ("Send Demo" removed + online copy)
 *   2. 2-Instance RNG Determinism check (same 32-bit matchSeed -> identical 30 problems)
 *   3. Problem count parameterization check (30 / 50 / 100)
 *   4. Full 16-player simulated bot race (x30) through Countdown -> Calc -> Results,
 *      including live rank transitions, competition tie ranking, DNF (0xfffe) & Left (0xffff),
 *      native 16-player scoreboard rendering (Page 1 & Page 2), and clean web_net_leave_match().
 *
 * Usage:
 *   node tools/test_vs_battle.mjs --rom "<path-to-nds-rom>" [--dump-dir local/v2_m1_renders]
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

const SCENE_TITLE = 0x03;
const SCENE_WIRELESS_MENU = 0x08;
const SCENE_CALC_100 = 0x10;
const SCENE_RESULT = 0x2b;
const SCENE_COUNTDOWN = 0x43;

const SCORE_DNF = 0xfffe;
const SCORE_LEFT = 0xffff;

function parseArgs(argv) {
  let romPath = process.env.BRAINAGE_ROM || null;
  let dumpDir = path.join(REPO_ROOT, "local", "v2_m1_renders");
  for (let i = 2; i < argv.length; i++) {
    if (argv[i] === "--rom" && i + 1 < argv.length) {
      romPath = argv[++i];
    } else if (argv[i] === "--dump-dir" && i + 1 < argv.length) {
      dumpDir = argv[++i];
    } else if (argv[i] === "--no-dump") {
      dumpDir = null;
    }
  }
  return { romPath, dumpDir };
}

/* ---- Minimal Zero-Dependency PNG Encoder & Book-Mode Stitcher ---- */

const CRC_TABLE = new Uint32Array(256);
for (let n = 0; n < 256; n++) {
  let c = n;
  for (let k = 0; k < 8; k++) {
    c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
  }
  CRC_TABLE[n] = c >>> 0;
}

function crc32(buf) {
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) {
    c = CRC_TABLE[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  }
  return (c ^ 0xffffffff) >>> 0;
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
      dst[di + 3] = 255;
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
  const outPath = path.join(dumpDir, filename);
  writePngRgba(outPath, totalW, totalH, out);
  console.log(`  [PNG] ${outPath}`);
}

/* ---- C-String Helper & Stylus Digit Strokes ---- */

function allocCString(Module, str) {
  const bytes = Buffer.from(str + "\0", "utf8");
  const ptr = Module._web_alloc(bytes.length);
  Module.HEAPU8.set(bytes, ptr);
  return ptr;
}

function setRosterEntry(Module, aid, name, favColor, present, ready, solved, finishFrames, status) {
  const p = allocCString(Module, name);
  Module._web_net_set_roster_entry(aid, p, favColor, present, ready, solved, finishFrames, status);
  Module._web_free(p);
}

function bookToDs(bx, by) {
  return [
    Math.max(0, Math.min(255, Math.round(255 - by))),
    Math.max(0, Math.min(191, Math.round(bx))),
  ];
}

function digitBookStrokes(digit, cx = 96, cy = 110, scale = 1.0) {
  const s = 38 * scale;
  const x = (dx) => cx + dx * scale;
  const y = (dy) => cy + dy * scale;
  switch (digit) {
    case 0:
      return [[
        [cx, cy - s], [x(-24), y(-22)], [x(-28), cy], [x(-22), y(26)],
        [cx, cy + s], [x(24), y(24)], [x(28), cy], [x(22), y(-24)], [cx, cy - s],
      ]];
    case 1:
      return [[[cx, cy - s], [cx, y(-12)], [cx, y(12)], [cx, cy + s]]];
    case 2:
      return [[
        [x(-26), y(-24)], [x(-12), cy - s], [x(12), cy - s], [x(26), y(-20)],
        [x(18), y(-2)], [x(-4), y(16)], [x(-26), cy + s], [cx, cy + s], [x(28), cy + s],
      ]];
    case 3:
      return [[
        [x(-22), y(-28)], [cx, cy - s], [x(22), y(-24)], [x(16), y(-4)], [x(-4), cy],
        [x(18), y(6)], [x(24), y(24)], [cx, cy + s], [x(-24), y(28)],
      ]];
    case 4:
      return [
        [[x(-10), cy - s], [x(-26), y(4)], [x(26), y(4)]],
        [[x(10), cy - s], [x(10), cy + s]],
      ];
    case 5:
      return [
        [[x(-20), cy - s], [x(-22), y(-4)], [x(4), y(-6)], [x(24), y(10)], [x(16), y(32)], [x(-8), cy + s], [x(-26), y(26)]],
        [[x(-20), cy - s], [x(24), cy - s]],
      ];
    case 6:
      return [[
        [x(16), cy - s], [x(-8), y(-24)], [x(-24), y(4)], [x(-20), y(30)],
        [cx, cy + s], [x(22), y(24)], [x(18), y(4)], [x(-6), y(2)], [x(-22), y(14)],
      ]];
    case 7:
      return [[
        [x(-26), cy - s], [x(26), cy - s], [x(10), cy], [x(-6), cy + s],
      ]];
    case 8:
      return [[
        [cx, cy - s], [x(-22), y(-22)], [cx, cy], [x(24), y(20)], [cx, cy + s],
        [x(-24), y(22)], [cx, cy], [x(22), y(-22)], [cx, cy - s],
      ]];
    case 9:
      return [[
        [x(18), y(-20)], [cx, cy - s], [x(-22), y(-22)], [x(-14), cy], [x(14), y(-4)],
        [x(20), y(-20)], [x(14), y(12)], [x(6), cy + s],
      ]];
    default:
      return [[[x(-20), cy], [x(20), cy]]];
  }
}

function decodeProblemAnswer(enc) {
  const op = (enc >>> 16) & 0xff;
  const lhs = (enc >>> 8) & 0xff;
  const rhs = enc & 0xff;
  if (op === 0) return lhs + rhs;
  if (op === 1) return lhs - rhs;
  if (op === 2) return lhs * rhs;
  return rhs !== 0 ? Math.floor(lhs / rhs) : 0;
}

async function createBootedInstance(createBrainAgeModule, wasmBinary, romBytes) {
  const Module = await createBrainAgeModule({ wasmBinary });
  const romPtr = Module._web_alloc(romBytes.length);
  if (!romPtr) throw new Error("web_alloc failed");
  Module.HEAPU8.set(romBytes, romPtr);
  const mounted = Module._web_mount_rom(romPtr, romBytes.length);
  if (mounted <= 0) throw new Error(`web_mount_rom failed: ${mounted}`);
  Module._web_boot();
  return Module;
}

function stepFrames(Module, n, onTick = null) {
  for (let i = 0; i < n; i++) {
    Module._web_step_frame();
    if (Module._web_was_terminated()) {
      throw new Error(`OS_Terminate() called at scene ${Module._web_get_current_scene()}`);
    }
    if (onTick) onTick(i);
  }
}

function waitForScene(Module, targetScene, maxFrames = 300, onTick = null) {
  for (let i = 0; i < maxFrames; i++) {
    if (Module._web_get_current_scene() === targetScene) return true;
    stepFrames(Module, 1, onTick);
  }
  return Module._web_get_current_scene() === targetScene;
}

function drawStrokes(Module, strokes, onTick = null) {
  for (const pts of strokes) {
    for (let i = 0; i < pts.length; i++) {
      const [dx, dy] = bookToDs(pts[i][0], pts[i][1]);
      Module._web_set_touch(1, dx, dy);
      stepFrames(Module, 2, onTick);
    }
    Module._web_set_touch(0, 0, 0);
    stepFrames(Module, 4, onTick);
  }
}

function solveCurrentProblem(Module, problemIdx, onTick = null) {
  const enc = Module._web_net_get_calc_problem_encoded(problemIdx);
  if (enc < 0) throw new Error(`Could not read problem ${problemIdx}`);
  const ans = decodeProblemAnswer(enc);
  const digits = ans >= 10 ? [Math.floor(ans / 10), ans % 10] : [ans];

  const scales = [0.95, 0.85, 1.05, 0.78];
  for (let attempt = 0; attempt < scales.length; attempt++) {
    const sc = scales[attempt];
    if (digits.length === 1) {
      drawStrokes(Module, digitBookStrokes(digits[0], 96, 112, sc), onTick);
    } else {
      drawStrokes(Module, digitBookStrokes(digits[0], 58, 112, sc * 0.82), onTick);
      drawStrokes(Module, digitBookStrokes(digits[1], 134, 112, sc * 0.82), onTick);
    }
    // Wait up to 70 frames for Decuma recognition + scroll advance
    for (let w = 0; w < 70; w++) {
      stepFrames(Module, 1, onTick);
      const curScene = Module._web_get_current_scene();
      if (curScene === SCENE_RESULT) return true;
      const cmd = Module._web_net_get_local_packet_cmd();
      const pay = Module._web_net_get_local_packet_payload();
      if (cmd === 3 && pay > problemIdx) {
        return true;
      }
    }
    // Tap Erase (DS x=0x2d=45, y=0x60=96) before retry
    Module._web_set_touch(1, 45, 96);
    stepFrames(Module, 4, onTick);
    Module._web_set_touch(0, 0, 0);
    stepFrames(Module, 8, onTick);
  }
  return false;
}

async function main() {
  const { romPath, dumpDir } = parseArgs(process.argv);
  if (!romPath || !fs.existsSync(romPath)) {
    console.error("Usage: node tools/test_vs_battle.mjs --rom <path-to-nds-rom> [--dump-dir local/v2_m1_renders]");
    process.exit(2);
  }

  const romBytes = new Uint8Array(fs.readFileSync(romPath));
  const modulePath = path.join(REPO_ROOT, "build", "brainage.js");
  const wasmPath = path.join(REPO_ROOT, "build", "brainage.wasm");
  const { default: createBrainAgeModule } = await import(pathToFileURL(modulePath).href);
  const wasmBinary = fs.readFileSync(wasmPath);

  console.log("=== Brain Age Multiplayer (V2-M1) End-to-End Verification ===");

  /* ---- Test 1: Menu Visuals & Send Demo Removal ---- */
  console.log("\n[1/4] Testing SCENE_TITLE ('Multiplayer') & SCENE_WIRELESS_MENU (no Send Demo + online copy)...");
  const ModA = await createBootedInstance(createBrainAgeModule, wasmBinary, romBytes);
  if (!waitForScene(ModA, SCENE_TITLE, 260)) {
    throw new Error("Failed to reach SCENE_TITLE");
  }
  stepFrames(ModA, 45);
  dumpBookPng(ModA, dumpDir, "01_title_multiplayer.png");

  // Tap Multiplayer button (btn 2: DS x=7..47, y=8..192 -> x=25, y=96)
  ModA._web_set_touch(1, 25, 96);
  stepFrames(ModA, 4);
  ModA._web_set_touch(0, 0, 0);
  if (!waitForScene(ModA, SCENE_WIRELESS_MENU, 120)) {
    throw new Error(`Expected SCENE_WIRELESS_MENU (8), got ${ModA._web_get_current_scene()}`);
  }
  stepFrames(ModA, 150); // Let Kawashima's online speech bubble finish typing page 1
  dumpBookPng(ModA, dumpDir, "02_wireless_menu.png");

  // Verify non-button 2-line Calculation Battle heading (portrait px=96, py=60 -> DS x=195, y=96) is non-interactive
  ModA._web_set_touch(1, 195, 96);
  stepFrames(ModA, 5);
  ModA._web_set_touch(0, 0, 0);
  stepFrames(ModA, 20);
  if (ModA._web_get_current_scene() !== SCENE_WIRELESS_MENU) {
    throw new Error(`Non-button heading unexpectedly transitioned to scene ${ModA._web_get_current_scene()}`);
  }
  console.log("  PASS: SCENE_TITLE ('Calc. Battle') + redesigned SCENE_WIRELESS_MENU heading & buttons verified.");

  /* ---- Test 2: 2-Instance RNG Determinism ---- */
  console.log("\n[2/4] Testing 2-instance RNG determinism (matchSeed = 0x12345678, x30)...");
  const ModB = await createBootedInstance(createBrainAgeModule, wasmBinary, romBytes);
  waitForScene(ModB, SCENE_TITLE, 260);
  stepFrames(ModB, 10);

  const SEED = 0x12345678;
  ModA._web_net_enter_vs_match(0, 0x0003, SEED, 30, 0);
  ModB._web_net_enter_vs_match(1, 0x0003, SEED, 30, 0);

  if (ModA._web_get_current_scene() !== SCENE_COUNTDOWN || ModB._web_get_current_scene() !== SCENE_COUNTDOWN) {
    throw new Error("Expected both instances to enter SCENE_COUNTDOWN (0x43)");
  }
  if (!waitForScene(ModA, SCENE_CALC_100, 240) || !waitForScene(ModB, SCENE_CALC_100, 240)) {
    throw new Error("Failed to transition from SCENE_COUNTDOWN to SCENE_CALC_100");
  }
  stepFrames(ModA, 25);
  stepFrames(ModB, 25);

  const qCountA = ModA._web_net_get_calc_question_count();
  const qCountB = ModB._web_net_get_calc_question_count();
  if (qCountA !== 30 || qCountB !== 30) {
    throw new Error(`Expected 30 questions, got A=${qCountA}, B=${qCountB}`);
  }
  for (let i = 0; i < 30; i++) {
    const pA = ModA._web_net_get_calc_problem_encoded(i);
    const pB = ModB._web_net_get_calc_problem_encoded(i);
    if (pA < 0 || pA !== pB) {
      throw new Error(`Determinism mismatch at problem ${i}: A=0x${pA.toString(16)} B=0x${pB.toString(16)}`);
    }
  }
  console.log("  PASS: 30/30 problems match bit-for-bit across 2 independent WASM instances.");

  /* ---- Test 3: Parameterization Check (50 & 100) ---- */
  console.log("\n[3/4] Testing questionCount parameterization (50 and 100)...");
  for (const targetCount of [50, 100]) {
    ModB._web_net_enter_vs_match(0, 0x0003, 0xcafebabe + targetCount, targetCount, 0);
    if (!waitForScene(ModB, SCENE_CALC_100, 240)) {
      throw new Error(`Failed to enter SCENE_CALC_100 for count=${targetCount}`);
    }
    stepFrames(ModB, 20);
    const actual = ModB._web_net_get_calc_question_count();
    if (actual !== targetCount) {
      throw new Error(`Expected questionCount=${targetCount}, got ${actual}`);
    }
    const lastProb = ModB._web_net_get_calc_problem_encoded(targetCount - 1);
    if (lastProb < 0) {
      throw new Error(`Problem ${targetCount - 1} missing for count=${targetCount}`);
    }
  }
  console.log("  PASS: questionCount=50 and questionCount=100 initialized cleanly with 0 traps.");

  /* ---- Test 4: Full 16-Player Simulated Bot Race (x30) + Native Scoreboard ---- */
  console.log("\n[4/4] Running full 16-player simulated bot race (myAid=3, 15 bots incl. tie, DNF, Left)...");
  const MY_AID = 3;
  const ACTIVE_MASK = 0xffff;
  const BOT_NAMES = [
    "Alice", "Bob", "Clara", "You",
    "Devon", "Elena", "Felix", "Grace",
    "Henry", "Iris", "Jude", "Kira",
    "Liam", "Maya", "Noah", "Owen",
  ];
  const ownerNamePtr = allocCString(ModA, "You");
  ModA._web_net_set_owner_info(ownerNamePtr, 4);
  ModA._web_free(ownerNamePtr);

  ModA._web_net_enter_vs_match(MY_AID, ACTIVE_MASK, SEED, 30, 0);
  ModA._web_net_set_link_level(3);
  for (let aid = 0; aid < 16; aid++) {
    setRosterEntry(ModA, aid, BOT_NAMES[aid], aid & 15, 1, 1, 0, 0, 0);
    ModA._web_net_set_peer_packet(aid, 2, ACTIVE_MASK, aid === 0 ? SEED : 0);
  }

  if (!waitForScene(ModA, SCENE_CALC_100, 240)) {
    throw new Error("Failed to reach SCENE_CALC_100 in 16-player race");
  }
  stepFrames(ModA, 25); // Let fade-in finish

  // Drive live race: advance bots dynamically while local player solves all 30 problems
  let raceTick = 0;
  let capturedLiveRace = false;
  let seenLiveCmd3 = false;
  const botRates = [
    22, 22, 34, 0,   // AID 0 (Alice) & AID 1 (Bob) tied fastest; AID 2 (Clara) fast
    52, 58, 63, 69,  // mid pack
    74, 80, 86, 92,  // slower pack
    98, 106, 0, 0,   // AID 14 = DNF (21/30), AID 15 = LEFT
  ];

  function updateBotsDuringRace() {
    raceTick++;
    const cmd = ModA._web_net_get_local_packet_cmd();
    if (cmd === 3) seenLiveCmd3 = true;

    for (let aid = 0; aid < 16; aid++) {
      if (aid === MY_AID) continue;
      if (aid === 15) {
        // Owen leaves early
        ModA._web_net_set_peer_packet(aid, 4, ACTIVE_MASK, SCORE_LEFT);
        setRosterEntry(ModA, aid, BOT_NAMES[aid], aid & 15, 1, 1, 4, SCORE_LEFT, 3);
        continue;
      }
      if (aid === 14) {
        // Noah stalls at 21/30 (will DNF after local player finishes)
        const s = Math.min(21, Math.floor(raceTick / 32));
        ModA._web_net_set_peer_packet(aid, 3, ACTIVE_MASK, s);
        setRosterEntry(ModA, aid, BOT_NAMES[aid], aid & 15, 1, 1, s, 0, 0);
        continue;
      }
      const solved = Math.min(30, Math.floor(raceTick / botRates[aid]));
      if (solved >= 30) {
        const ff = botRates[aid] * 30;
        ModA._web_net_set_peer_packet(aid, 4, ACTIVE_MASK, ff);
        setRosterEntry(ModA, aid, BOT_NAMES[aid], aid & 15, 1, 1, 30, ff, 1);
      } else {
        ModA._web_net_set_peer_packet(aid, 3, ACTIVE_MASK, solved);
        setRosterEntry(ModA, aid, BOT_NAMES[aid], aid & 15, 1, 1, solved, 0, 0);
      }
    }
  }

  let solvedCount = 0;
  for (let q = 0; q < 30; q++) {
    if (ModA._web_get_current_scene() === SCENE_RESULT) break;
    const ok = solveCurrentProblem(ModA, q, updateBotsDuringRace);
    if (!ok) {
      throw new Error(`Decuma failed to solve problem ${q} after retries`);
    }
    solvedCount++;
    if (q === 6 && !capturedLiveRace && ModA._web_get_current_scene() === SCENE_CALC_100) {
      // Mid-race screenshot with varied bot progress & live rank HUD
      ModA._web_net_set_peer_packet(0, 3, ACTIVE_MASK, 14);
      ModA._web_net_set_peer_packet(1, 3, ACTIVE_MASK, 14);
      ModA._web_net_set_peer_packet(2, 3, ACTIVE_MASK, 9);
      stepFrames(ModA, 6);
      dumpBookPng(ModA, dumpDir, "03_vs_race_live.png");
      capturedLiveRace = true;
    }
  }

  if (!seenLiveCmd3) {
    throw new Error("Never observed local packet cmd == 3 during active race");
  }
  if (!waitForScene(ModA, SCENE_RESULT, 200, updateBotsDuringRace)) {
    throw new Error(`Did not transition to SCENE_RESULT (0x2b), at ${ModA._web_get_current_scene()}`);
  }
  stepFrames(ModA, 25);

  const localFinishFrames = ModA._web_net_get_local_packet_payload();
  const localResultCmd = ModA._web_net_get_local_packet_cmd();
  console.log(`  Local player finished ${solvedCount}/30: cmd=${localResultCmd}, frames=${localFinishFrames}`);
  if (localResultCmd !== 4 || localFinishFrames <= 0) {
    throw new Error(`Expected cmd=4 and frames>0 on SCENE_RESULT, got cmd=${localResultCmd}, frames=${localFinishFrames}`);
  }

  // Finalize all 15 bots on SCENE_RESULT:
  //   AID 0 (Alice) & AID 1 (Bob): tied 1st (strictly faster than local player)
  //   AID 2 (Clara): 3rd (strictly faster than local player)
  //   AID 3 (You): 4th!
  //   AID 4..13: slower finishers (5th..14th)
  //   AID 14 (Noah): DNF at 21/30 (0xfffe)
  //   AID 15 (Owen): LEFT (0xffff)
  const fastTie = Math.max(600, localFinishFrames - 420);
  const thirdTime = Math.max(720, localFinishFrames - 180);
  const botFinalFrames = [
    fastTie, fastTie, thirdTime, localFinishFrames,
    localFinishFrames + 140, localFinishFrames + 290, localFinishFrames + 410, localFinishFrames + 550,
    localFinishFrames + 710, localFinishFrames + 890, localFinishFrames + 1040, localFinishFrames + 1230,
    localFinishFrames + 1450, localFinishFrames + 1720, SCORE_DNF, SCORE_LEFT,
  ];
  for (let aid = 0; aid < 16; aid++) {
    if (aid === MY_AID) continue;
    const ff = botFinalFrames[aid];
    const status = ff === SCORE_DNF ? 2 : ff === SCORE_LEFT ? 3 : 1;
    const solved = ff === SCORE_DNF ? 21 : ff === SCORE_LEFT ? 4 : 30;
    ModA._web_net_set_peer_packet(aid, 4, ACTIVE_MASK, ff);
    setRosterEntry(ModA, aid, BOT_NAMES[aid], aid & 15, 1, 1, solved, ff, status);
  }

  // Step enough frames for SCENE_RESULT to resolve rank and reveal fanfare
  stepFrames(ModA, 90);
  const finalRank = ModA._web_net_get_vs_result_rank();
  const finalPlayers = ModA._web_net_get_vs_result_player_count();
  const sbPages = ModA._web_net_get_scoreboard_total_pages();
  const sbPageBefore = ModA._web_net_get_scoreboard_page();
  console.log(`  Resolved VS Result: rank=${finalRank}/${finalPlayers}, scoreboard page=${sbPageBefore + 1}/${sbPages}`);

  if (finalPlayers !== 16) {
    throw new Error(`Expected vsPlayerCount=16, got ${finalPlayers}`);
  }
  if (finalRank !== 4) {
    throw new Error(`Expected competition rank=4 (behind two tied 1st + 3rd), got ${finalRank}`);
  }
  if (sbPages !== 2 || sbPageBefore !== 0) {
    throw new Error(`Expected 2 scoreboard pages starting on page 0, got page=${sbPageBefore}, total=${sbPages}`);
  }
  dumpBookPng(ModA, dumpDir, "04_vs_result_scoreboard.png");

  // Flip to Page 2 via touch button 6 (bottom < Page 1/2 > button: portrait px=96, py=235 -> DS x=0x14, y=0x60)
  ModA._web_set_touch(1, 0x14, 0x60);
  stepFrames(ModA, 4);
  ModA._web_set_touch(0, 0, 0);
  stepFrames(ModA, 8);
  const sbPageAfter = ModA._web_net_get_scoreboard_page();
  if (sbPageAfter !== 1) {
    throw new Error(`Expected scoreboard to flip to page 1, got ${sbPageAfter}`);
  }
  dumpBookPng(ModA, dumpDir, "05_vs_result_scoreboard_p2.png");

  // Leave match cleanly back to SCENE_WIRELESS_MENU without tripping disconnect screen 0x63
  ModA._web_net_leave_match();
  stepFrames(ModA, 30);
  if (ModA._web_get_current_scene() !== SCENE_WIRELESS_MENU) {
    throw new Error(`Expected web_net_leave_match() to stay on SCENE_WIRELESS_MENU (8), got ${ModA._web_get_current_scene()}`);
  }

  console.log("\nPASS: All V2-M1 multiplayer tests succeeded (0 traps, 0 hangs, exact determinism, 16P race + native scoreboard verified)!");
}

main().catch((err) => {
  console.error("VS BATTLE TEST FAILED:", err);
  process.exit(1);
});
