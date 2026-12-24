/* HLE Nintendo DS Microphone (`MIC_*`) & Non-Blocking Incremental `asr_hmm` Driver.
 *
 * Implements:
 *   - MIC_Init / MIC_AdjustAutoSampling / MIC_StartAutoSampling /
 *     MIC_StopAutoSampling / MIC_GetLastSamplingAddress
 *   - Circular PCM buffer writing matching Asri_MicReadChunk() byte-for-byte
 *     (11,025 Hz signed 16-bit PCM, 0x6400-byte ring buffer, wrap callback).
 *   - Non-blocking per-frame incremental execution of Asri_RecognitionThread
 *     so speech recognition never blocks the browser main thread, and
 *     MicRec_Stop() completes immediately when mic is OFF or ON.
 */

#include "hle_mic.h"
#include "recognition_mic.h"
#include "sdk/hw_regs.h"
#include <stdint.h>
#include <string.h>

/* ---- asr_hmm globals & internal functions ---- */

typedef struct {
    void  (*callback)(int, short *);
    short *status;
} AsrWorkerArgs;

typedef struct {
    short code;
    short labels[10];
    short scores[10];
} AsrRecogResult;

extern unsigned int   data_020e6100;
extern unsigned int   data_020e60fc;
extern unsigned short data_020e60e0;
extern short          data_020e60ec;
extern short          data_020e60f0;
extern unsigned char  data_020e6108[];
extern short          data_020e62bc[];
extern MicSettings    data_020e6120;

extern void  OS_InitMutex(void *);
extern void  OS_InitTick(void);
extern void  OS_InitAlarm(void);
extern int   OS_IsTickAvailable(void);
extern int   OS_IsAlarmAvailable(void);
extern void  OS_EnableInterrupts(void);
extern void  Asri_MicFullCallback(int, void *);
extern int   Asri_StartSession(void);
extern int   Asri_MicReadChunk(void);
extern int   Asri_ProcessAudioSamples(const short *, int);
extern short Asri_GetResultWordId(short);
extern short Asri_GetResultScore(short);

/* ---- MIC Hardware State ---- */

static uint8_t     g_fallback_mic_buf[256];
static int         g_mic_enabled = 0;
static int         g_mic_sampling = 0;
static MicSettings g_mic_cfg;
static uint32_t    g_mic_write_off = 0;
static uint32_t    g_mic_last_addr = 0;
static uint32_t    g_mic_sample_rate = 11025u;
static uint32_t    g_mic_pushed_total = 0;
static uint32_t    g_mic_chunks_processed = 0;

/* ---- Incremental ASR Session State ---- */

static int     g_asr_active = 0;
static void  (*g_asr_callback)(int, short *) = 0;
static short  *g_asr_status = 0;

void hle_mic_reset(void) {
    g_mic_sampling = 0;
    memset(&g_mic_cfg, 0, sizeof(g_mic_cfg));
    g_mic_write_off = 0;
    g_mic_last_addr = (uint32_t)(uintptr_t)g_fallback_mic_buf;
    g_mic_sample_rate = 11025u;
    g_mic_pushed_total = 0;
    g_mic_chunks_processed = 0;
    g_asr_active = 0;
    g_asr_callback = 0;
    g_asr_status = 0;
}

void hle_mic_set_enabled(int enabled) {
    g_mic_enabled = enabled ? 1 : 0;
}

int hle_mic_is_enabled(void) {
    return g_mic_enabled;
}

int hle_mic_is_sampling(void) {
    return g_mic_sampling;
}

uint32_t hle_mic_get_sample_rate(void) {
    return g_mic_sample_rate;
}

uint32_t hle_mic_get_pushed_count(void) {
    return g_mic_pushed_total;
}

uint32_t hle_mic_get_chunks_processed(void) {
    return g_mic_chunks_processed;
}

int hle_mic_is_asr_active(void) {
    return g_asr_active;
}

/* ---- NitroSDK MIC_* HLE ---- */

void MIC_Init(void) {
    g_mic_sampling = 0;
    g_mic_write_off = 0;
    g_mic_last_addr = (uint32_t)(uintptr_t)g_fallback_mic_buf;
}

static uint32_t period_to_rate(uint32_t period) {
    /* DS ARM7 clock = 33,513,982 Hz; period = 0xBDF (3039) -> ~11,025 Hz */
    if (period < 512u) return 11025u;
    uint32_t hz = 33513982u / (period + 1u);
    if (hz >= 10900u && hz <= 11150u) return 11025u;
    if (hz >= 8000u  && hz <= 8300u)  return 8192u;
    if (hz >= 15900u && hz <= 16500u) return 16384u;
    return hz;
}

int MIC_AdjustAutoSampling(const void *param_ptr) {
    const MicSettings *cfg = (const MicSettings *)param_ptr;
    if (!cfg || !cfg->buffer || cfg->size < 4u) {
        return 1; /* MIC_RESULT_ILLEGAL_PARAMETER */
    }
    g_mic_cfg = *cfg;
    g_mic_sample_rate = period_to_rate(cfg->period);
    g_mic_write_off = 0u;
    /* Set last_addr to base - 2 (or base - 1 for 8-bit) so producer + step == base
     * until the first real sample arrives, matching Asri_MicReadChunk(). */
    {
        uint32_t base = (uint32_t)(uintptr_t)cfg->buffer;
        int is_8bit = (cfg->mode == 0 || cfg->mode == 2);
        g_mic_last_addr = base - (is_8bit ? 1u : 2u);
    }
    g_mic_sampling = 1;
    return 0; /* MIC_RESULT_SUCCESS */
}

int MIC_StartAutoSampling(const void *param_ptr) {
    return MIC_AdjustAutoSampling(param_ptr);
}

int MIC_StopAutoSampling(void) {
    g_mic_sampling = 0;
    return 0; /* MIC_RESULT_SUCCESS */
}

uint32_t MIC_GetLastSamplingAddress(void) {
    return g_mic_last_addr;
}

/* ---- Browser / Test PCM Sample Ingestion ---- */

int hle_mic_push_samples(const int16_t *pcm, int count) {
    int i;
    if (!g_mic_enabled || !g_mic_sampling || !g_mic_cfg.buffer || g_mic_cfg.size < 4u || !pcm || count <= 0) {
        return 0;
    }

    uint8_t *buf = (uint8_t *)g_mic_cfg.buffer;
    uint32_t base = (uint32_t)(uintptr_t)buf;
    uint32_t sz = g_mic_cfg.size;
    int mode = g_mic_cfg.mode;
    int is_8bit = (mode == 0 || mode == 2);
    int is_unsigned = (mode == 0 || mode == 1 || mode == 4);
    int written = 0;

    for (i = 0; i < count; i++) {
        int32_t s = (int32_t)pcm[i];
        if (is_8bit) {
            uint8_t v = is_unsigned ? (uint8_t)((s >> 8) + 128) : (uint8_t)(s >> 8);
            buf[g_mic_write_off] = v;
            g_mic_last_addr = base + g_mic_write_off;
            g_mic_write_off += 1u;
        } else {
            uint16_t v = is_unsigned ? (uint16_t)((s + 32768) & 0xFFFF) : (uint16_t)(s & 0xFFFF);
            if (g_mic_write_off + 2u > sz) {
                g_mic_write_off = 0u;
            }
            buf[g_mic_write_off + 0u] = (uint8_t)(v & 0xFFu);
            buf[g_mic_write_off + 1u] = (uint8_t)((v >> 8) & 0xFFu);
            g_mic_last_addr = base + g_mic_write_off;
            g_mic_write_off += 2u;
        }
        written++;
        g_mic_pushed_total++;

        if (g_mic_write_off >= sz) {
            if (g_mic_cfg.repeat) {
                g_mic_write_off = 0u;
                if (g_mic_cfg.full_callback) {
                    g_mic_cfg.full_callback(0, g_mic_cfg.full_argument);
                }
            } else {
                g_mic_sampling = 0;
                if (g_mic_cfg.full_callback) {
                    g_mic_cfg.full_callback(0, g_mic_cfg.full_argument);
                }
                break;
            }
        }
    }
    return written;
}

/* ---- Non-Blocking Incremental ASR Engine ---- */

static void asr_finish_session(int result) {
    void (*cb)(int, short *) = g_asr_callback;
    short *status = g_asr_status;
    int event = 3;

    g_asr_active = 0;
    g_asr_callback = 0;
    g_asr_status = 0;

    if (MIC_StopAutoSampling()) {
        if (status) *status = -129;
        event = 3;
    } else if (status) {
        *status = (short)result;
        if (result > 0) {
            AsrRecogResult *report = (AsrRecogResult *)status;
            int i;
            for (i = 0; i < 10; i++) {
                report->labels[i] = Asri_GetResultWordId((short)(i + 1));
                report->scores[i] = Asri_GetResultScore((short)(i + 1));
            }
            if (status[1] == -1) {
                *status = -7;
                event = 3;
            } else {
                event = 2;
            }
        } else {
            event = 3;
        }
    }

    data_020e60f0 = 0;
    if (cb) {
        cb(event, status);
    }
}

void hle_mic_asr_start(const void *worker_args) {
    const AsrWorkerArgs *args = (const AsrWorkerArgs *)worker_args;
    if (!args || !args->callback || !args->status) {
        return;
    }

    void (*cb)(int, short *) = args->callback;
    short *status = args->status;

    data_020e60e0 = 0;
    if (!data_020e6100) {
        *status = -129;
        data_020e60f0 = 0;
        cb(3, status);
        return;
    }

    if (!OS_IsAlarmAvailable()) {
        if (!OS_IsTickAvailable()) {
            OS_InitTick();
        }
        OS_InitAlarm();
    }
    REG_IME = 1;
    OS_EnableInterrupts();
    OS_InitMutex(data_020e6108);

    data_020e60ec = 0;
    data_020e60fc = data_020e6100;
    data_020e6120.mode = 5;
    data_020e6120.buffer = (void *)(uintptr_t)data_020e6100;
    data_020e6120.size = 0x6400u;
    data_020e6120.period = 0xbdfu;
    data_020e6120.repeat = 1;
    data_020e6120.full_callback = Asri_MicFullCallback;
    data_020e6120.full_argument = 0;

    if (MIC_AdjustAutoSampling(&data_020e6120)) {
        *status = -129;
        data_020e60f0 = 0;
        cb(3, status);
        return;
    }

    {
        int begin = Asri_StartSession();
        if (begin) {
            MIC_StopAutoSampling();
            *status = (short)begin;
            data_020e60f0 = 0;
            cb(3, status);
            return;
        }
    }

    data_020e60f0 = 1;
    g_asr_callback = cb;
    g_asr_status = status;
    g_asr_active = 1;
}

void hle_mic_asr_flush_stop(void) {
    if (!g_asr_active) {
        return;
    }
    int result = Asri_ProcessAudioSamples(data_020e62bc, 0);
    asr_finish_session(result);
}

void hle_mic_asr_step(void) {
    int chunks = 0;
    if (!g_asr_active) {
        return;
    }

    if (!data_020e60f0) {
        hle_mic_asr_flush_stop();
        return;
    }

    if (!g_mic_enabled) {
        /* Mic OFF: stay cleanly idle without blocking or trapping */
        return;
    }

    /* Process up to 4 available 128-sample chunks per 60 Hz frame (~46 ms of 11.025 kHz audio) */
    while (chunks < 4 && g_asr_active) {
        if (!data_020e60f0) {
            hle_mic_asr_flush_stop();
            return;
        }
        int fresh = Asri_MicReadChunk();
        if (!fresh) {
            break;
        }
        chunks++;
        g_mic_chunks_processed++;
        int result = Asri_ProcessAudioSamples(data_020e62bc, 128);
        if (result == 128) {
            if (!data_020e60e0) {
                data_020e60e0 = 1;
                if (g_asr_status) *g_asr_status = 0;
                if (g_asr_callback) g_asr_callback(4, g_asr_status);
            }
            result = 0;
        }
        if (result != 0) {
            asr_finish_session(result);
            return;
        }
    }
}
