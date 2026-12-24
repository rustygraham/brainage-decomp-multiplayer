/**
 * Opt-in Microphone Downsampler AudioWorkletProcessor for brainage-web.
 *
 * Captures mono Float32 microphone audio at AudioContext.sampleRate, linearly
 * downsamples to the Nintendo DS ASR rate (default 11,025 Hz), quantizes to
 * Int16 PCM, and posts small batches + peak level back to main.js.
 */

const BATCH_SAMPLES = 256;

class BrainAgeMicProcessor extends AudioWorkletProcessor {
  constructor() {
    super();
    this.targetRate = 11025;
    this.phase = 0;
    this.prevSample = 0;
    this.batch = new Int16Array(BATCH_SAMPLES);
    this.batchLen = 0;
    this.peak = 0;

    this.port.onmessage = (ev) => {
      const msg = ev.data;
      if (msg && msg.type === "rate" && msg.value >= 4000 && msg.value <= 24000) {
        this.targetRate = msg.value;
      }
    };
  }

  process(inputs) {
    const input = inputs[0];
    if (!input || input.length === 0 || !input[0]) return true;
    const ch = input[0];
    const ratio = sampleRate / this.targetRate;

    while (this.phase < ch.length) {
      const idx = Math.floor(this.phase);
      const frac = this.phase - idx;
      const s0 = idx === 0 ? this.prevSample : ch[idx - 1];
      const s1 = ch[idx];
      const v = s0 + (s1 - s0) * frac;
      const absV = Math.abs(v);
      if (absV > this.peak) this.peak = absV;

      const clamped = Math.max(-1, Math.min(1, v));
      this.batch[this.batchLen++] = Math.round(clamped * 32767);
      if (this.batchLen >= BATCH_SAMPLES) {
        const out = this.batch;
        const level = this.peak;
        this.batch = new Int16Array(BATCH_SAMPLES);
        this.batchLen = 0;
        this.peak = 0;
        this.port.postMessage({ type: "pcm", samples: out, level }, [out.buffer]);
      }
      this.phase += ratio;
    }

    this.phase -= ch.length;
    this.prevSample = ch[ch.length - 1];
    return true;
  }
}

registerProcessor("brainage-mic-processor", BrainAgeMicProcessor);
