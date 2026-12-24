/**
 * Glitch-free stereo AudioWorkletProcessor for brainage-web DS SDAT audio.
 *
 * Maintains a circular stereo jitter buffer (~2048..4096 frames target, ~42..85 ms
 * @ 48 kHz) with:
 *   - Smooth per-sample gain ramping (zero mute/volume clicks)
 *   - Periodic buffer-fill status back to main.js for gentle drift locking
 *   - Click-free exponential decay on underrun and soft fade on reset
 */

const RING_FRAMES = 16384;      // ~341 ms @ 48 kHz capacity
const MAX_QUEUED_FRAMES = 8192; // Hard ceiling (~170 ms) only if tab resumes from stall
const TARGET_RESET_FILL = 2560; // ~53 ms target when clamping an extreme stall burst

class BrainAgeAudioProcessor extends AudioWorkletProcessor {
  constructor() {
    super();
    this.ringL = new Float32Array(RING_FRAMES);
    this.ringR = new Float32Array(RING_FRAMES);
    this.readIdx = 0;
    this.writeIdx = 0;
    this.buffered = 0;
    this.volume = 0.8;
    this.muted = false;
    this.curGain = 0.8;
    this.lastL = 0;
    this.lastR = 0;
    this.fadeInSamples = 0;
    this.reportCounter = 0;

    this.port.onmessage = (ev) => {
      const msg = ev.data;
      if (!msg) return;
      if (msg.type === "samples" && msg.data) {
        const interleaved = msg.data;
        const frames = interleaved.length >>> 1;
        if (this.buffered + frames > MAX_QUEUED_FRAMES) {
          // Only happens after an extreme stall; drop excess down to target with short crossfade
          const drop = Math.max(0, this.buffered + frames - TARGET_RESET_FILL);
          const actualDrop = Math.min(drop, this.buffered);
          this.readIdx = (this.readIdx + actualDrop) % RING_FRAMES;
          this.buffered -= actualDrop;
          this.fadeInSamples = 64;
        }
        for (let i = 0; i < frames; i++) {
          if (this.buffered >= RING_FRAMES) break;
          this.ringL[this.writeIdx] = interleaved[i * 2];
          this.ringR[this.writeIdx] = interleaved[i * 2 + 1];
          this.writeIdx = (this.writeIdx + 1) % RING_FRAMES;
          this.buffered++;
        }
      } else if (msg.type === "reset") {
        this.readIdx = 0;
        this.writeIdx = 0;
        this.buffered = 0;
        this.fadeInSamples = 64;
      } else if (msg.type === "volume") {
        this.volume = Math.max(0, Math.min(1, Number(msg.value) || 0));
      } else if (msg.type === "mute") {
        this.muted = Boolean(msg.muted);
      }
    };
  }

  process(_inputs, outputs) {
    const out = outputs[0];
    if (!out || out.length === 0) return true;
    const outL = out[0];
    const outR = out.length > 1 ? out[1] : out[0];
    const n = outL.length;
    const targetGain = this.muted ? 0.0 : this.volume;

    for (let i = 0; i < n; i++) {
      this.curGain += (targetGain - this.curGain) * 0.008;
      let l, r;
      if (this.buffered > 0) {
        l = this.ringL[this.readIdx];
        r = this.ringR[this.readIdx];
        this.readIdx = (this.readIdx + 1) % RING_FRAMES;
        this.buffered--;
        if (this.fadeInSamples > 0) {
          const t = (64 - this.fadeInSamples) / 64;
          l = this.lastL * (1 - t) + l * t;
          r = this.lastR * (1 - t) + r * t;
          this.fadeInSamples--;
        }
        this.lastL = l;
        this.lastR = r;
      } else {
        this.lastL *= 0.96;
        this.lastR *= 0.96;
        l = this.lastL;
        r = this.lastR;
        this.fadeInSamples = 32;
      }
      outL[i] = l * this.curGain;
      if (outR !== outL) {
        outR[i] = r * this.curGain;
      }
    }

    // Report fill level ~every 27 ms (10 quanta @ 48 kHz) for drift-free pacing
    this.reportCounter++;
    if (this.reportCounter >= 10) {
      this.reportCounter = 0;
      this.port.postMessage({ type: "status", buffered: this.buffered });
    }
    return true;
  }
}

registerProcessor("brainage-audio-processor", BrainAgeAudioProcessor);
