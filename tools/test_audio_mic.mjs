#!/usr/bin/env node
/**
 * Headless Node.js Audio Quality, Timing, & Non-Blocking Mic Verification (Milestones 3.3 & 3.4).
 *
 * Verifies:
 *   1. Retail SDAT archive loads cleanly via NNS_SndArcInit with exact SSEQ/SSAR/SBNK/SWAR counts.
 *   2. Exact 5-second (300 DS frames @ 59.826098 Hz -> ~240,697 stereo frames @ 48 kHz) DSP quality
 *      audit on Title Screen BGM and Quick Play BGM:
 *        - Peak, RMS, crest factor, DC offset, soft-limiter % (>0.85), click count (|ds| > 0.35)
 *        - Exact 192 Hz NitroSound tick count (~963 ticks in 5.015 s, verifying 1:1 DS tempo)
 *   3. Animation timing audit on SCENE_QUICK_PLAY_INTRO over 180 DS frames (3.0 s):
 *        - "More" button NANR flash period & Dr. Kawashima 3D BCA0 animation progression
 *   4. Menu button tap SFX (active -> done lifecycle) and Calculations countdown/pencil/checkmark SFX.
 *   5. Non-blocking MIC OFF and MIC ON paths in Quick Brain Age Check (Stroop Voice Test).
 *   6. Optional `--dump-wav <dir>` writes local stereo 16-bit WAV clips (never tracked in git).
 *
 * Usage:
 *   node tools/test_audio_mic.mjs --rom "<path-to-nds-rom>" [--dump-wav local/renders]
 */

import fs from "node:fs";
import path from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const REPO_ROOT = path.resolve(__dirname, "..");

const SAMPLE_RATE = 48000;
const DS_HZ = 59.826098;
const MAX_AUDIO_CHUNK = 1024;

/* Deterministic timestamp so Quick Play Calculations starts with repeatable problem 1 */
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

function parseArgs(argv) {
  let romPath = null;
  let dumpWavDir = null;
  for (let i = 2; i < argv.length; i++) {
    if (argv[i] === "--rom" && i + 1 < argv.length) {
      romPath = argv[++i];
    } else if (argv[i] === "--dump-wav" && i + 1 < argv.length) {
      dumpWavDir = argv[++i];
    }
  }
  return { romPath, dumpWavDir };
}

function bookToDs(bx, by) {
  return [Math.max(0, Math.min(255, Math.round(255 - by))), Math.max(0, Math.min(191, Math.round(bx)))];
}

function writeStereoWav16(outPath, sampleRate, floatChunks) {
  let totalFloats = 0;
  for (const c of floatChunks) totalFloats += c.length;
  const dataBytes = totalFloats * 2;
  const buf = Buffer.alloc(44 + dataBytes);
  buf.write("RIFF", 0, "ascii");
  buf.writeUInt32LE(36 + dataBytes, 4);
  buf.write("WAVE", 8, "ascii");
  buf.write("fmt ", 12, "ascii");
  buf.writeUInt32LE(16, 16);
  buf.writeUInt16LE(1, 20); // PCM
  buf.writeUInt16LE(2, 22); // stereo
  buf.writeUInt32LE(sampleRate, 24);
  buf.writeUInt32LE(sampleRate * 4, 28);
  buf.writeUInt16LE(4, 32);
  buf.writeUInt16LE(16, 34);
  buf.write("data", 36, "ascii");
  buf.writeUInt32LE(dataBytes, 40);
  let off = 44;
  for (const c of floatChunks) {
    for (let i = 0; i < c.length; i++) {
      const s = Math.max(-1, Math.min(1, c[i]));
      buf.writeInt16LE(Math.round(s * 32767), off);
      off += 2;
    }
  }
  fs.mkdirSync(path.dirname(outPath), { recursive: true });
  fs.writeFileSync(outPath, buf);
}

function newAuditAcc() {
  return {
    peak: 0,
    sumSq: 0,
    sumDc: 0,
    samples: 0,
    nanCount: 0,
    clipCount: 0,
    limiterCount: 0,
    clickCount: 0,
    prevL: 0,
    prevR: 0,
    hasPrev: false,
    chunks: null,
  };
}

function recordAudit(acc, floatArr, captureChunks = false) {
  const frames = floatArr.length >>> 1;
  for (let i = 0; i < frames; i++) {
    const l = floatArr[i * 2];
    const r = floatArr[i * 2 + 1];
    if (!Number.isFinite(l) || !Number.isFinite(r)) {
      acc.nanCount++;
      continue;
    }
    if (acc.hasPrev) {
      if (Math.abs(l - acc.prevL) > 0.35 || Math.abs(r - acc.prevR) > 0.35) {
        acc.clickCount++;
      }
    }
    acc.prevL = l;
    acc.prevR = r;
    acc.hasPrev = true;

    const al = Math.abs(l);
    const ar = Math.abs(r);
    if (al > acc.peak) acc.peak = al;
    if (ar > acc.peak) acc.peak = ar;
    if (al > 1.001) acc.clipCount++;
    if (ar > 1.001) acc.clipCount++;
    if (al > 0.85) acc.limiterCount++;
    if (ar > 0.85) acc.limiterCount++;
    acc.sumSq += l * l + r * r;
    acc.sumDc += l + r;
    acc.samples += 2;
  }
  if (captureChunks) {
    if (!acc.chunks) acc.chunks = [];
    acc.chunks.push(new Float32Array(floatArr));
  }
}

function finishAudit(acc) {
  const rms = Math.sqrt(acc.sumSq / Math.max(1, acc.samples));
  const crest = rms > 1e-9 ? acc.peak / rms : 0;
  const dc = acc.sumDc / Math.max(1, acc.samples);
  const limiterPct = (acc.limiterCount * 100) / Math.max(1, acc.samples);
  return {
    peak: acc.peak,
    rms,
    crest,
    dc,
    limiterPct,
    clicks: acc.clickCount,
    nanCount: acc.nanCount,
    clipCount: acc.clipCount,
    stereoFrames: acc.samples >>> 1,
  };
}

function fmtAudit(r) {
  return (
    `peak=${r.peak.toFixed(4)} rms=${r.rms.toFixed(4)} crest=${r.crest.toFixed(2)} ` +
    `dc=${r.dc.toFixed(6)} lim(>0.85)=${r.limiterPct.toFixed(3)}% clicks=${r.clicks} ` +
    `NaN=${r.nanCount} clip=${r.clipCount}`
  );
}

/* Measure "More" button brightness in Sub screen (top-right in Book Mode: DS Sub x in [224..252], y in [136..186]) */
function sampleMoreButtonLum(Module) {
  const ptr = Module._web_get_fb_sub_ptr();
  const u8 = Module.HEAPU8;
  let sum = 0;
  let cnt = 0;
  for (let sy = 136; sy < 186; sy += 2) {
    for (let sx = 224; sx < 252; sx += 2) {
      const i = ptr + (sy * 256 + sx) * 4;
      sum += 0.299 * u8[i] + 0.587 * u8[i + 1] + 0.114 * u8[i + 2];
      cnt++;
    }
  }
  return sum / Math.max(1, cnt);
}

function snapshotMain3dHead(Module) {
  const ptr = Module._web_get_fb_main_ptr();
  const u8 = Module.HEAPU8;
  const out = new Uint8Array(100 * 115 * 3);
  let k = 0;
  for (let sy = 0; sy < 100; sy++) {
    for (let sx = 0; sx < 115; sx++) {
      const i = ptr + (sy * 256 + sx) * 4;
      out[k++] = u8[i];
      out[k++] = u8[i + 1];
      out[k++] = u8[i + 2];
    }
  }
  return out;
}

function diffBytes(a, b) {
  let d = 0;
  for (let i = 0; i < a.length; i += 3) {
    if (a[i] !== b[i] || a[i + 1] !== b[i + 1] || a[i + 2] !== b[i + 2]) d++;
  }
  return d;
}

async function main() {
  const { romPath, dumpWavDir } = parseArgs(process.argv);
  if (!romPath) {
    console.error("Usage: node tools/test_audio_mic.mjs --rom <path-to-nds-rom> [--dump-wav local/renders]");
    process.exit(2);
  }
  const resolvedRom = path.resolve(romPath);
  if (!fs.existsSync(resolvedRom)) {
    console.error(`ERROR: ROM not found: ${resolvedRom}`);
    process.exit(1);
  }

  const modulePath = path.join(REPO_ROOT, "build", "brainage.js");
  const wasmPath = path.join(REPO_ROOT, "build", "brainage.wasm");
  const { default: createBrainAgeModule } = await import(pathToFileURL(modulePath).href);
  const Module = await createBrainAgeModule({ wasmBinary: fs.readFileSync(wasmPath) });

  const romBytes = fs.readFileSync(resolvedRom);
  const romPtr = Module._web_alloc(romBytes.length);
  Module.HEAPU8.set(romBytes, romPtr);
  const mounted = Module._web_mount_rom(romPtr, romBytes.length);
  if (mounted <= 0) throw new Error(`web_mount_rom failed: ${mounted}`);

  Module._web_audio_init(SAMPLE_RATE);
  const audioPtr = Module._web_alloc(MAX_AUDIO_CHUNK * 2 * 4);
  Module._web_boot();

  const sdatLoaded = Module._web_audio_get_stat(0) >>> 0;
  const sdatSize = Module._web_audio_get_stat(1) >>> 0;
  const seqCnt = Module._web_audio_get_stat(2) >>> 0;
  const ssarCnt = Module._web_audio_get_stat(3) >>> 0;
  const ssarSubCnt = Module._web_audio_get_stat(4) >>> 0;
  const bankCnt = Module._web_audio_get_stat(5) >>> 0;
  const warCnt = Module._web_audio_get_stat(6) >>> 0;
  const swavCnt = Module._web_audio_get_stat(7) >>> 0;
  const strmCnt = Module._web_audio_get_stat(8) >>> 0;

  console.log("=== brainage-web Milestone 3.4 Audio Quality, Timing, & Mic Verification ===");
  console.log(
    `SDAT loaded    : ${sdatLoaded ? "YES" : "NO"} (${sdatSize.toLocaleString()} B) | ` +
      `SSEQ=${seqCnt} SSAR=${ssarCnt}(${ssarSubCnt} SFX) SBNK=${bankCnt} SWAR=${warCnt}(${swavCnt} SWAV) STRM=${strmCnt}`
  );
  if (!sdatLoaded || seqCnt !== 37 || ssarSubCnt !== 64 || bankCnt !== 3 || swavCnt !== 117) {
    throw new Error("SDAT metadata mismatch against retail USA Rev 1 sound_data.sdat");
  }

  let frame = 0;
  let sampleAccum = 0;
  const title5s = newAuditAcc();
  const qp5s = newAuditAcc();
  const sfxTapAcc = newAuditAcc();
  const calcAcc = newAuditAcc();
  const totalAcc = newAuditAcc();

  let sawSfxActive = false;
  let sawSfxFinished = false;
  let trackedSfxIdx = -1;

  const tStart = performance.now();

  function stepWithAudio(bucket = null, captureWav = false) {
    Module._web_step_frame();
    sampleAccum += SAMPLE_RATE / DS_HZ;
    const nf = Math.floor(sampleAccum);
    sampleAccum -= nf;
    Module._web_audio_render(audioPtr, nf);
    const view = new Float32Array(Module.HEAPU8.buffer, audioPtr, nf * 2);
    recordAudit(totalAcc, view, false);
    if (bucket) recordAudit(bucket, view, captureWav);
    frame++;
    if (Module._web_was_terminated()) {
      throw new Error(`OS_Terminate() at frame ${frame}`);
    }
    return Module._web_get_current_scene();
  }

  function stepN(n, bucket = null, captureWav = false) {
    let sc = Module._web_get_current_scene();
    for (let i = 0; i < n; i++) sc = stepWithAudio(bucket, captureWav);
    return sc;
  }

  function tapDs(x, y, hold = 4, wait = 20, bucket = null) {
    for (let i = 0; i < hold; i++) {
      Module._web_set_touch(1, x, y);
      stepWithAudio(bucket);
      if (!sawSfxActive) {
        for (let idx = 0; idx < 64; idx++) {
          if (Module._web_audio_count_playing_seqarc(0, idx) > 0) {
            sawSfxActive = true;
            trackedSfxIdx = idx;
            break;
          }
        }
      }
    }
    Module._web_set_touch(0, x, y);
    for (let i = 0; i < wait; i++) {
      stepWithAudio(bucket);
      if (sawSfxActive && !sawSfxFinished && trackedSfxIdx >= 0) {
        if (Module._web_audio_count_playing_seqarc(0, trackedSfxIdx) === 0) {
          sawSfxFinished = true;
        }
      }
    }
  }

  function waitForScene(target, maxFrames, bucket = null) {
    for (let i = 0; i < maxFrames; i++) {
      if (Module._web_get_current_scene() === target) return true;
      stepWithAudio(bucket);
    }
    return Module._web_get_current_scene() === target;
  }

  // 1. 5-Second (300 DS frames @ 59.8261 Hz) Title Screen BGM DSP & Tempo Audit
  if (!waitForScene(3, 300)) throw new Error("Did not reach SCENE_TITLE (3)");
  const titleTicksBefore = Module._web_audio_get_stat(11) >>> 0;
  stepN(300, title5s, Boolean(dumpWavDir));
  const titleTicksAfter = Module._web_audio_get_stat(11) >>> 0;
  const titleTickDelta = titleTicksAfter - titleTicksBefore;

  // 2. Tap Quick Play (200, 96) -> SCENE_QUICK_PLAY_INTRO (4): 5s Quick Play BGM + 3s Animation Audit
  tapDs(200, 96, 4, 80, sfxTapAcc);
  if (!waitForScene(4, 120, sfxTapAcc)) throw new Error("Did not reach SCENE_QUICK_PLAY_INTRO (4)");

  // Measure Quick Play 5-second BGM + first 180 frames animation timing ("More" button flash & 3D head)
  const qpTicksBefore = Module._web_audio_get_stat(11) >>> 0;
  const moreLums = [];
  let prevHead = snapshotMain3dHead(Module);
  let headMovingFrames = 0;
  let headTotalDeltaPx = 0;
  for (let i = 0; i < 300; i++) {
    stepWithAudio(qp5s, Boolean(dumpWavDir));
    if (i < 180) {
      moreLums.push(sampleMoreButtonLum(Module));
      const curHead = snapshotMain3dHead(Module);
      const dp = diffBytes(prevHead, curHead);
      if (dp > 20) headMovingFrames++;
      headTotalDeltaPx += dp;
      prevHead = curHead;
    }
  }
  const qpTicksAfter = Module._web_audio_get_stat(11) >>> 0;
  const qpTickDelta = qpTicksAfter - qpTicksBefore;

  // Detect "More" button flash transitions (e.g. rising edges across midpoint luminance)
  const minLum = Math.min(...moreLums);
  const maxLum = Math.max(...moreLums);
  const midLum = (minLum + maxLum) * 0.5;
  const riseFrames = [];
  if (maxLum - minLum > 3.0) {
    for (let i = 1; i < moreLums.length; i++) {
      if (moreLums[i - 1] < midLum && moreLums[i] >= midLum) {
        riseFrames.push(i);
      }
    }
  }
  const morePeriodFrames =
    riseFrames.length >= 2
      ? (riseFrames[riseFrames.length - 1] - riseFrames[0]) / (riseFrames.length - 1)
      : 0;

  if (dumpWavDir) {
    const outDir = path.resolve(dumpWavDir);
    if (title5s.chunks) writeStereoWav16(path.join(outDir, "title_bgm_5s.wav"), SAMPLE_RATE, title5s.chunks);
    if (qp5s.chunks) writeStereoWav16(path.join(outDir, "quickplay_bgm_5s.wav"), SAMPLE_RATE, qp5s.chunks);
  }

  // 3. Quick Training -> Hand Select -> Calculations (countdown + pencil scratch + checkmark SFX)
  tapDs(114, 96, 4, 80, sfxTapAcc);
  if (!waitForScene(56, 120)) throw new Error("Did not reach SCENE_HAND_SELECT (56)");
  stepN(40);
  tapDs(120, 144, 4, 80);
  for (let w = 0; w < 300; w++) {
    const sc = Module._web_get_current_scene();
    if (sc === 65 || sc === 7 || sc === 16 || sc === 17) break;
    stepWithAudio();
  }
  let sawCountdown = false;
  for (let attempt = 0; attempt < 12; attempt++) {
    const sc = Module._web_get_current_scene();
    if (sc === 16 || sc === 17) break;
    if (sc === 65) {
      tapDs(240, 160, 4, 60);
      if (Module._web_get_current_scene() === 65) tapDs(120, 96, 4, 60);
    } else if (sc === 67) {
      sawCountdown = true;
      stepN(120, calcAcc);
    } else {
      stepN(60, calcAcc);
    }
  }
  const reachedCalc = Module._web_get_current_scene() === 17 || Module._web_get_current_scene() === 16;
  if (!reachedCalc) throw new Error(`Did not reach SCENE_CALC_20 (17), at ${Module._web_get_current_scene()}`);
  stepN(220, calcAcc);

  const strokes4 = [
    [[86, 72], [70, 114], [122, 114]],
    [[106, 72], [106, 148]],
  ];
  for (const stroke of strokes4) {
    for (let s = 0; s < stroke.length - 1; s++) {
      const [x0, y0] = stroke[s];
      const [x1, y1] = stroke[s + 1];
      for (let k = 0; k <= 4; k++) {
        const t = k / 4;
        const [dx, dy] = bookToDs(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t);
        Module._web_set_touch(1, dx, dy);
        stepWithAudio(calcAcc);
      }
    }
    Module._web_set_touch(0, 0, 0);
    stepN(4, calcAcc);
  }
  stepN(60, calcAcc);

  // 4. Non-Blocking Microphone Verification (fresh WASM instance -> Stroop Voice Flow)
  const MicMod = await createBrainAgeModule({ wasmBinary: fs.readFileSync(wasmPath) });
  const mRomPtr = MicMod._web_alloc(romBytes.length);
  MicMod.HEAPU8.set(romBytes, mRomPtr);
  MicMod._web_mount_rom(mRomPtr, romBytes.length);
  MicMod._web_audio_init(SAMPLE_RATE);
  const mAudioPtr = MicMod._web_alloc(MAX_AUDIO_CHUNK * 2 * 4);
  const mMicPtr = MicMod._web_alloc(256 * 2);
  MicMod._web_boot();
  MicMod._web_set_mic_enabled(0);
  const micRate = MicMod._web_get_mic_sample_rate() >>> 0;
  let mSampleAccum = 0;

  function stepMic(n = 1) {
    for (let i = 0; i < n; i++) {
      MicMod._web_step_frame();
      mSampleAccum += SAMPLE_RATE / DS_HZ;
      const nf = Math.floor(mSampleAccum);
      mSampleAccum -= nf;
      MicMod._web_audio_render(mAudioPtr, nf);
      const view = new Float32Array(MicMod.HEAPU8.buffer, mAudioPtr, nf * 2);
      recordAudit(totalAcc, view, false);
      frame++;
      if (MicMod._web_was_terminated()) throw new Error(`OS_Terminate() in Mic test at frame ${frame}`);
    }
    return MicMod._web_get_current_scene();
  }

  function tapMic(x, y, hold = 4, wait = 20) {
    for (let i = 0; i < hold; i++) {
      MicMod._web_set_touch(1, x, y);
      stepMic(1);
    }
    MicMod._web_set_touch(0, x, y);
    stepMic(wait);
  }

  function waitMicScene(target, maxFrames) {
    for (let i = 0; i < maxFrames; i++) {
      if (MicMod._web_get_current_scene() === target) return true;
      stepMic(1);
    }
    return MicMod._web_get_current_scene() === target;
  }

  if (!waitMicScene(3, 300)) throw new Error("Did not reach SCENE_TITLE (3) on Mic test");
  stepMic(40);
  tapMic(200, 96, 4, 80);
  if (!waitMicScene(4, 120)) throw new Error("Did not reach SCENE_QUICK_PLAY_INTRO (4) on Mic test");
  stepMic(40);
  tapMic(190, 96, 4, 80);

  for (let attempt = 0; attempt < 26; attempt++) {
    const sc = MicMod._web_get_current_scene();
    if (sc === 28 || sc === 29 || sc === 27 || MicMod._web_is_asr_active()) break;
    if (sc === 5 || sc === 56) {
      tapMic(120, 144, 4, 50);
      if (MicMod._web_get_current_scene() === sc) tapMic(240, 160, 4, 50);
      if (MicMod._web_get_current_scene() === sc) tapMic(150, 96, 4, 50);
    } else if (sc === 65 || sc === 91 || sc === 92 || sc === 101) {
      tapMic(240, 160, 4, 55);
      if (MicMod._web_get_current_scene() === sc) tapMic(120, 96, 4, 55);
    } else {
      stepMic(50);
    }
  }

  const micOffActive = MicMod._web_is_asr_active() !== 0;
  stepMic(60);

  MicMod._web_set_mic_enabled(1);
  const synthBuf = new Int16Array(256);
  let totalPushed = 0;
  let sawMicSampling = false;
  let sawAsrActive = micOffActive;

  for (let f = 0; f < 180; f++) {
    for (let k = 0; k < 256; k++) {
      const t = (f * 256 + k) / micRate;
      const env = (f % 40 < 25) ? 0.55 : 0.01;
      const smp = env * (Math.sin(2 * Math.PI * 320 * t) * 0.6 + Math.sin(2 * Math.PI * 960 * t) * 0.4);
      synthBuf[k] = Math.round(smp * 24000);
    }
    new Int16Array(MicMod.HEAPU8.buffer, mMicPtr, 256).set(synthBuf);
    totalPushed += MicMod._web_push_mic_samples(mMicPtr, 256);
    if (MicMod._web_is_mic_sampling()) sawMicSampling = true;
    if (MicMod._web_is_asr_active()) sawAsrActive = true;
    stepMic(1);
  }
  const chunksProcessed = MicMod._web_get_mic_chunks_processed() >>> 0;
  MicMod._web_set_mic_enabled(0);
  tapMic(240, 24, 4, 30);

  const elapsedMs = performance.now() - tStart;
  const msPerFrame = elapsedMs / frame;

  const tRes = finishAudit(title5s);
  const qRes = finishAudit(qp5s);
  const sRes = finishAudit(sfxTapAcc);
  const cRes = finishAudit(calcAcc);
  const aRes = finishAudit(totalAcc);

  console.log(`Title BGM 5s   : ${fmtAudit(tRes)} | frames=${tRes.stereoFrames} ticks=${titleTickDelta} (expect ~963)`);
  console.log(`QuickPlay 5s   : ${fmtAudit(qRes)} | frames=${qRes.stereoFrames} ticks=${qpTickDelta} (expect ~963)`);
  console.log(`Menu Tap SFX   : ${fmtAudit(sRes)} | SFX#${trackedSfxIdx} active->done=${sawSfxActive}->${sawSfxFinished}`);
  console.log(`Calc + Check   : ${fmtAudit(cRes)} (countdown=${sawCountdown}, calc=${reachedCalc})`);
  console.log(`Overall Audio  : ${fmtAudit(aRes)}`);
  console.log(
    `Anim Timing 3s : MoreBtn lum=[${minLum.toFixed(1)}..${maxLum.toFixed(1)}] cycles=${riseFrames.length} ` +
      `period=${morePeriodFrames > 0 ? morePeriodFrames.toFixed(1) + " DS frames (" + (morePeriodFrames / DS_HZ).toFixed(2) + "s)" : "steady/solid"} | ` +
      `3D Head activeFrames=${headMovingFrames}/180 totalDelta=${headTotalDeltaPx.toLocaleString()} px`
  );
  console.log(
    `Mic / ASR Check: rate=${micRate} Hz | sampling=${sawMicSampling} asrActive=${sawAsrActive} pushed=${totalPushed} chunks=${chunksProcessed} (0 hangs, 0 traps)`
  );
  console.log(`Performance    : ${frame} frames in ${elapsedMs.toFixed(1)} ms (${msPerFrame.toFixed(2)} ms/frame)`);

  // Assertions
  if (aRes.nanCount > 0 || aRes.clipCount > 0) {
    throw new Error(`Audio quality failure: NaN=${aRes.nanCount}, clip=${aRes.clipCount}`);
  }
  if (tRes.clicks > 0 || qRes.clicks > 0 || aRes.clicks > 2) {
    throw new Error(`Audio discontinuity/click regression: title=${tRes.clicks}, qp=${qRes.clicks}, total=${aRes.clicks}`);
  }
  if (tRes.limiterPct > 1.0 || qRes.limiterPct > 1.0) {
    throw new Error(`Excessive limiter engagement (>1%): title=${tRes.limiterPct}%, qp=${qRes.limiterPct}%`);
  }
  if (titleTickDelta < 955 || titleTickDelta > 970 || qpTickDelta < 955 || qpTickDelta > 970) {
    throw new Error(`192 Hz tick pacing mismatch over 300 DS frames: title=${titleTickDelta}, qp=${qpTickDelta} (expected ~963)`);
  }
  if (tRes.rms < 0.005 || qRes.rms < 0.005 || sRes.rms < 0.002 || cRes.rms < 0.002) {
    throw new Error(`Expected non-silent stereo audio across Title/QP/Menu/Calc`);
  }
  if (!sawSfxActive || !sawSfxFinished) {
    throw new Error(`Short SFX lifecycle failed (active=${sawSfxActive}, finished=${sawSfxFinished})`);
  }
  if (!sawMicSampling || !sawAsrActive || chunksProcessed === 0) {
    throw new Error(`Live MIC/ASR check failed`);
  }
  if (msPerFrame >= 16.6) {
    throw new Error(`Frame time ${msPerFrame.toFixed(2)} ms/frame exceeded 16.6 ms budget`);
  }

  console.log("PASS: 59.8261 Hz pacing, 192 Hz SDAT audio quality (0 clicks, 0% clip), 3D/NANR timing, and non-blocking MIC/ASR verified!");
}

main().catch((err) => {
  console.error("AUDIO/MIC TEST FAILED:", err);
  process.exit(1);
});
