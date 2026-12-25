/* Software Nintendo DS SDAT Synthesizer & Stereo Mixer for brainage-web.
 *
 * Implements:
 *   - SDAT archive parser (SYMB/INFO/FAT/FILE) loaded via hle_fs
 *   - SSEQ & SSAR sequence bytecode interpreter (192 Hz NitroSound clock)
 *   - SBNK instrument resolver (PCM/ADPCM, PSG Pulse, PSG Noise, Drumset, Key-Split)
 *   - SWAR / SWAV lazy decoder (PCM8, PCM16, DS IMA-ADPCM with loop support)
 *   - NitroSound dB ADSR envelope, LFO modulation, pitch bend, portamento, volume fades
 *   - Multi-channel linear-interpolated stereo float32 mixer with soft limiting.
 */

#include "audio_sdat.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ---- NitroFS Hooks (provided by hle_fs.c) ---- */

typedef struct {
    uint8_t  pad00[0x20];
    uint32_t top;
    uint32_t bottom;
    uint8_t  pad28[0x20];
} FsFileMirror;

extern void     FS_InitFile(void *file);
extern int      FS_OpenFile(void *file, const char *path);
extern int32_t  FS_ReadFile(void *file, void *dst, int32_t len);
extern int      FS_CloseFile(void *file);

/* ---- Little-Endian Unaligned Helpers ---- */

static inline uint16_t rd16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline int16_t rds16(const uint8_t *p) {
    return (int16_t)rd16(p);
}

static inline uint32_t rd24(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}

static inline uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

/* ---- NitroSound Exact Tables ---- */

/* Standard IMA-ADPCM tables (Nintendo DS hardware) */
static const int8_t kAdpcmIndexTable[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static const int16_t kAdpcmStepTable[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
    19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
    50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

/* NitroSound linear amplitude dB table (0..127 -> 20*log10(v/127) in 0.1 dB, -723..0).
 * NitroSound's SND_CalcDecibelSquare uses 40*log10(v/127) = clamp(2 * linear, -723, 0). */
static const int16_t kDecibelLinearTable[128] = {
    -723, -422, -362, -326, -301, -282, -266, -253,
    -241, -231, -222, -213, -206, -199, -192, -186,
    -181, -176, -171, -166, -162, -157, -153, -149,
    -146, -142, -139, -135, -132, -129, -126, -123,
    -121, -118, -115, -113, -110, -108, -105, -103,
    -101,  -99,  -97,  -95,  -93,  -91,  -89,  -87,
     -85,  -83,  -81,  -80,  -78,  -76,  -75,  -73,
     -72,  -70,  -69,  -67,  -66,  -64,  -63,  -62,
     -60,  -59,  -58,  -56,  -55,  -54,  -53,  -51,
     -50,  -49,  -48,  -47,  -46,  -44,  -43,  -42,
     -41,  -40,  -39,  -38,  -37,  -36,  -35,  -34,
     -33,  -32,  -31,  -30,  -29,  -28,  -27,  -26,
     -25,  -24,  -24,  -23,  -22,  -21,  -20,  -19,
     -18,  -18,  -17,  -16,  -15,  -14,  -14,  -13,
     -12,  -11,  -11,  -10,   -9,   -8,   -8,   -7,
      -6,   -5,   -5,   -4,   -3,   -3,   -2,    0
};

/* NitroSound attack rate table for rates 109..127 */
static const uint8_t kAttackHighTable[19] = {
    145, 130, 117, 105, 94, 84, 75, 67, 60, 54,
     48,  43,  38,  34, 30, 27, 24, 21,  0
};

/* PSG duty cycle thresholds (out of 8 phases, 0..7) */
static const uint8_t kPsgDutyHigh[8] = { 1, 2, 3, 4, 5, 6, 7, 0 };

/* NitroSound LFO sine table (quarter wave, 32 entries) */
static const int8_t kSinTable[32] = {
    0, 6, 12, 19, 25, 31, 37, 43,
    49, 54, 60, 65, 71, 76, 81, 85,
    90, 94, 98, 102, 106, 109, 112, 115,
    117, 120, 122, 123, 125, 126, 126, 127
};

static inline int32_t snd_attack_coeff(uint8_t r) {
    if (r >= 127u) return 0;
    if (r >= 109u) return (int32_t)kAttackHighTable[r - 109u];
    return (int32_t)(255u - r);
}

static inline int32_t snd_decay_step(uint8_t r) {
    if (r >= 127u) return 0xFFFF;
    if (r == 126u) return 0x3C00;
    if (r >= 50u)  return (int32_t)(0x1E00u / (uint32_t)(126u - r));
    return (int32_t)(r * 2u + 1u);
}

static inline int32_t snd_sin_lfo(uint32_t phase_idx) {
    uint32_t p = phase_idx & 127u;
    if (p < 32u) return (int32_t)kSinTable[p];
    if (p < 64u) return (int32_t)kSinTable[63u - p];
    if (p < 96u) return -(int32_t)kSinTable[p - 64u];
    return -(int32_t)kSinTable[127u - p];
}

static inline int16_t snd_db_sq(int v) {
    if (v <= 0) return -723;
    if (v >= 127) return 0;
    int32_t db2 = (int32_t)kDecibelLinearTable[v] * 2;
    return (db2 < -723) ? -723 : (int16_t)db2;
}

static inline float db_tenth_to_gain(float db_tenth) {
    if (db_tenth <= -720.0f) return 0.0f;
    if (db_tenth >= 0.0f)    return 1.0f;
    return powf(10.0f, db_tenth / 200.0f);
}

/* ---- SDAT Parsed Metadata ---- */

#define MAX_SEQS        128
#define MAX_SEQARCS     8
#define MAX_BANKS       16
#define MAX_WARS        16
#define MAX_PLAYERS_DEF 16
#define MAX_SEQ_SLOTS   16
#define MAX_TRACKS      16
#define MAX_VOICES      24

typedef struct {
    uint32_t off;
    uint32_t size;
} FatEntry;

typedef struct {
    int      valid;
    uint16_t file_id;
    uint16_t bank_id;
    uint8_t  vol;
    uint8_t  cpr;
    uint8_t  ppr;
    uint8_t  player_no;
} SeqInfo;

typedef struct {
    int      valid;
    uint16_t file_id;
    uint32_t sub_count;
} SeqArcInfo;

typedef struct {
    int      valid;
    uint16_t file_id;
    uint16_t wars[4];
} BankInfo;

typedef struct {
    int16_t *pcm;
    uint32_t num_samples;
    uint32_t loop_start;
    uint32_t loop_end;
    uint32_t sample_rate;
    uint8_t  loop;
    uint8_t  decoded;
} DecodedSwav;

typedef struct {
    int          valid;
    uint16_t     file_id;
    uint32_t     swav_count;
    DecodedSwav *swavs;
} WarInfo;

typedef struct {
    uint8_t  type;     /* 1=PCM/ADPCM, 2=PSG Pulse, 3=PSG Noise */
    uint16_t swav_id;  /* or PSG duty (0..7) */
    uint16_t war_id;   /* resolved global WAR index */
    uint8_t  orig_key;
    uint8_t  attack;
    uint8_t  decay;
    uint8_t  sustain;
    uint8_t  release;
    uint8_t  pan;
} ResolvedInst;

/* ---- Sequencer & Voice Runtime State ---- */

typedef struct {
    int      active;
    uint32_t pc;
    int32_t  wait;
    uint16_t prg;
    uint8_t  vol;
    uint8_t  expr;
    uint8_t  pan;          /* 0..127, 64=center */
    int8_t   transpose;
    int8_t   pitch_bend;   /* -128..127 */
    uint8_t  bend_range;   /* semitones, default 2 */
    uint8_t  prio;
    uint8_t  note_wait;
    uint8_t  tie;
    uint8_t  porta_on;
    uint8_t  porta_key;
    uint8_t  porta_time;
    uint8_t  mod_type;     /* 0=pitch, 1=vol, 2=pan */
    uint8_t  mod_depth;
    uint8_t  mod_range;
    uint8_t  mod_speed;
    uint16_t mod_delay;
    int16_t  sweep_pitch;
    int16_t  ext_pitch;    /* NNS_SndPlayerSetTrackPitch (1/64 semitone) */
    int16_t  ovr_atk, ovr_dec, ovr_sus, ovr_rel; /* -1 = use inst */
    int      cmp_flag;
    uint32_t call_stack[4];
    int      call_depth;
    uint32_t loop_pc[4];
    uint8_t  loop_cnt[4];
    int      loop_depth;
} SeqTrack;

typedef struct {
    int            active;
    uint32_t       handle;
    int            is_seqarc;
    int            seq_no;     /* SSEQ id or SSAR arc_no */
    int            sub_idx;    /* SSAR sub index */
    int            player_no;
    uint16_t       bank_id;
    const uint8_t *base;       /* sequence bytecode base */
    uint32_t       base_len;
    int            paused;
    uint16_t       tempo;
    uint32_t       tempo_acc;
    uint8_t        seq_vol;    /* from INFO */
    uint8_t        master_vol; /* 0xC2 */
    float          ext_vol;    /* 0..127 (NNS_SndPlayerSetVolume / MoveVolume) */
    float          ext_vol_target;
    int            ext_vol_frames;
    int            stop_fade;
    int16_t        vars[16];
    SeqTrack       tracks[MAX_TRACKS];
} SeqPlayer;

enum {
    ENV_ATTACK  = 0,
    ENV_DECAY   = 1,
    ENV_SUSTAIN = 2,
    ENV_RELEASE = 3
};

typedef struct {
    int            active;
    int            player_slot;
    int            track_idx;
    uint32_t       age;
    uint8_t        prio;
    uint8_t        type;       /* 1=PCM, 2=PSG Pulse, 3=PSG Noise */
    uint8_t        key;
    uint8_t        orig_key;
    uint8_t        vel;
    uint8_t        inst_pan;
    uint8_t        duty;       /* PSG pulse duty 0..7 */
    uint16_t       lfsr;       /* PSG noise state */
    int32_t        dur_ticks;  /* remaining gate ticks; <0 = tie/indefinite */
    int            released;
    /* Sample playback */
    const DecodedSwav *swav;
    double         pos;
    double         psg_phase;
    /* Envelope (NitroSound dB * 128, -92544..0) */
    int            env_stage;
    int32_t        env_val;
    int32_t        atk_coeff;
    int32_t        dec_step;
    int32_t        sus_val;
    int32_t        rel_step;
    /* Modulation & Portamento */
    uint32_t       mod_delay_cnt;
    uint32_t       mod_phase;
    float          porta_cur;   /* current pitch offset in semitones */
    float          porta_step;  /* per 192Hz tick */
    /* Per-sample de-click & zipper-free gain smoothing */
    float          cur_gain_l;
    float          cur_gain_r;
    int            stopping;    /* 1 = fast 2.5ms fade-out to silence before deactivating */
} Voice;

/* ---- Global Audio State ---- */

static uint8_t   *g_sdat_buf = 0;
static uint32_t   g_sdat_size = 0;
static FatEntry  *g_fat = 0;
static uint32_t   g_fat_count = 0;

static SeqInfo    g_seqs[MAX_SEQS];
static uint32_t   g_seq_count = 0;
static SeqArcInfo g_seqarcs[MAX_SEQARCS];
static uint32_t   g_seqarc_count = 0;
static uint32_t   g_seqarc_sub_total = 0;
static BankInfo   g_banks[MAX_BANKS];
static uint32_t   g_bank_count = 0;
static WarInfo    g_wars[MAX_WARS];
static uint32_t   g_war_count = 0;
static uint32_t   g_swav_total = 0;
static uint32_t   g_strm_count = 0;

static SeqPlayer  g_players[MAX_SEQ_SLOTS];
static Voice      g_voices[MAX_VOICES];
static int16_t    g_global_vars[16];
static uint32_t   g_handle_gen = 1;
static uint32_t   g_voice_age = 1;
static uint32_t   g_rng_state = 0x12345678u;

static uint32_t   g_sample_rate = 48000u;
static double     g_tick_accum = 0.0;
static double     g_fade_accum = 0.0;
static uint32_t   g_total_192hz_ticks = 0u;
static int        g_rendered_since_frame = 0;
static float      g_lpf_l = 0.0f;
static float      g_lpf_r = 0.0f;

static inline uint32_t snd_rand(void) {
    g_rng_state = g_rng_state * 1664525u + 1013904223u;
    return (g_rng_state >> 16) & 0x7FFFu;
}

/* ---- Cleanup & Initialization ---- */

static void free_sdat_data(void) {
    uint32_t w, s;
    for (w = 0; w < g_war_count; w++) {
        if (g_wars[w].swavs) {
            for (s = 0; s < g_wars[w].swav_count; s++) {
                free(g_wars[w].swavs[s].pcm);
            }
            free(g_wars[w].swavs);
            g_wars[w].swavs = 0;
        }
    }
    free(g_fat);
    g_fat = 0;
    g_fat_count = 0;
    free(g_sdat_buf);
    g_sdat_buf = 0;
    g_sdat_size = 0;
    memset(g_seqs, 0, sizeof(g_seqs));
    memset(g_seqarcs, 0, sizeof(g_seqarcs));
    memset(g_banks, 0, sizeof(g_banks));
    memset(g_wars, 0, sizeof(g_wars));
    g_seq_count = 0;
    g_seqarc_count = 0;
    g_seqarc_sub_total = 0;
    g_bank_count = 0;
    g_war_count = 0;
    g_swav_total = 0;
    g_strm_count = 0;
}

void audio_sdat_stop_all(void) {
    memset(g_players, 0, sizeof(g_players));
    memset(g_voices, 0, sizeof(g_voices));
}

void audio_sdat_reset(void) {
    audio_sdat_stop_all();
    free_sdat_data();
    memset(g_global_vars, -1, sizeof(g_global_vars));
    g_handle_gen = 1;
    g_voice_age = 1;
    g_tick_accum = 0.0;
    g_fade_accum = 0.0;
    g_total_192hz_ticks = 0u;
    g_rendered_since_frame = 0;
    g_lpf_l = 0.0f;
    g_lpf_r = 0.0f;
}

void audio_sdat_init(uint32_t sample_rate) {
    if (sample_rate >= 8000u && sample_rate <= 96000u) {
        g_sample_rate = sample_rate;
    } else {
        g_sample_rate = 48000u;
    }
    audio_sdat_reset();
}

void audio_sdat_set_sample_rate(uint32_t sample_rate) {
    if (sample_rate >= 8000u && sample_rate <= 96000u) {
        g_sample_rate = sample_rate;
    }
}

uint32_t audio_sdat_get_sample_rate(void) {
    return g_sample_rate;
}

/* ---- SDAT Archive Parser ---- */

static const uint8_t *get_fat_file(uint16_t fid, uint32_t *out_sz) {
    if (!g_sdat_buf || fid >= g_fat_count) {
        if (out_sz) *out_sz = 0;
        return 0;
    }
    uint32_t off = g_fat[fid].off;
    uint32_t sz  = g_fat[fid].size;
    if (off >= g_sdat_size || sz == 0u || off + sz > g_sdat_size) {
        if (out_sz) *out_sz = 0;
        return 0;
    }
    if (out_sz) *out_sz = sz;
    return g_sdat_buf + off;
}

int audio_sdat_load_archive(const char *path) {
    FsFileMirror f;
    uint32_t fsize;
    uint32_t info_off, fat_off;
    uint32_t i;

    if (!path || !path[0]) {
        return 0;
    }

    audio_sdat_stop_all();
    free_sdat_data();

    FS_InitFile(&f);
    if (!FS_OpenFile(&f, path)) {
        return 0;
    }
    fsize = (f.bottom >= f.top) ? (f.bottom - f.top) : 0u;
    if (fsize < 0x40u) {
        FS_CloseFile(&f);
        return 0;
    }
    g_sdat_buf = (uint8_t *)malloc(fsize);
    if (!g_sdat_buf) {
        FS_CloseFile(&f);
        return 0;
    }
    if ((uint32_t)FS_ReadFile(&f, g_sdat_buf, (int32_t)fsize) != fsize) {
        FS_CloseFile(&f);
        free_sdat_data();
        return 0;
    }
    FS_CloseFile(&f);
    g_sdat_size = fsize;

    if (memcmp(g_sdat_buf, "SDAT", 4) != 0) {
        free_sdat_data();
        return 0;
    }

    info_off = rd32(g_sdat_buf + 0x18u);
    fat_off  = rd32(g_sdat_buf + 0x20u);
    if (info_off + 0x28u > fsize || fat_off + 12u > fsize) {
        free_sdat_data();
        return 0;
    }

    /* Parse FAT */
    g_fat_count = rd32(g_sdat_buf + fat_off + 8u);
    if (fat_off + 12u + g_fat_count * 16u > fsize) {
        free_sdat_data();
        return 0;
    }
    g_fat = (FatEntry *)calloc(g_fat_count, sizeof(FatEntry));
    if (!g_fat) {
        free_sdat_data();
        return 0;
    }
    for (i = 0; i < g_fat_count; i++) {
        const uint8_t *fe = g_sdat_buf + fat_off + 12u + i * 16u;
        g_fat[i].off  = rd32(fe + 0u);
        g_fat[i].size = rd32(fe + 4u);
    }

    /* Parse INFO sub-tables */
    {
        uint32_t seq_off    = rd32(g_sdat_buf + info_off + 8u + 0u * 4u);
        uint32_t seqarc_off = rd32(g_sdat_buf + info_off + 8u + 1u * 4u);
        uint32_t bank_off   = rd32(g_sdat_buf + info_off + 8u + 2u * 4u);
        uint32_t war_off    = rd32(g_sdat_buf + info_off + 8u + 3u * 4u);
        uint32_t strm_off   = rd32(g_sdat_buf + info_off + 8u + 7u * 4u);

        if (seq_off && info_off + seq_off + 4u <= fsize) {
            const uint8_t *tbl = g_sdat_buf + info_off + seq_off;
            uint32_t cnt = rd32(tbl);
            if (cnt > MAX_SEQS) cnt = MAX_SEQS;
            g_seq_count = cnt;
            for (i = 0; i < cnt; i++) {
                uint32_t e = rd32(tbl + 4u + i * 4u);
                if (e && info_off + e + 12u <= fsize) {
                    const uint8_t *p = g_sdat_buf + info_off + e;
                    g_seqs[i].valid     = 1;
                    g_seqs[i].file_id   = rd16(p + 0u);
                    g_seqs[i].bank_id   = rd16(p + 4u);
                    g_seqs[i].vol       = p[6];
                    g_seqs[i].cpr       = p[7];
                    g_seqs[i].ppr       = p[8];
                    g_seqs[i].player_no = p[9];
                }
            }
        }

        if (seqarc_off && info_off + seqarc_off + 4u <= fsize) {
            const uint8_t *tbl = g_sdat_buf + info_off + seqarc_off;
            uint32_t cnt = rd32(tbl);
            if (cnt > MAX_SEQARCS) cnt = MAX_SEQARCS;
            g_seqarc_count = cnt;
            for (i = 0; i < cnt; i++) {
                uint32_t e = rd32(tbl + 4u + i * 4u);
                if (e && info_off + e + 4u <= fsize) {
                    uint16_t fid = rd16(g_sdat_buf + info_off + e);
                    uint32_t sz = 0;
                    const uint8_t *ssar = get_fat_file(fid, &sz);
                    if (ssar && sz >= 0x20u && memcmp(ssar, "SSAR", 4) == 0) {
                        uint32_t sc = rd32(ssar + 0x1Cu);
                        g_seqarcs[i].valid     = 1;
                        g_seqarcs[i].file_id   = fid;
                        g_seqarcs[i].sub_count = sc;
                        g_seqarc_sub_total += sc;
                    }
                }
            }
        }

        if (bank_off && info_off + bank_off + 4u <= fsize) {
            const uint8_t *tbl = g_sdat_buf + info_off + bank_off;
            uint32_t cnt = rd32(tbl);
            if (cnt > MAX_BANKS) cnt = MAX_BANKS;
            g_bank_count = cnt;
            for (i = 0; i < cnt; i++) {
                uint32_t e = rd32(tbl + 4u + i * 4u);
                if (e && info_off + e + 12u <= fsize) {
                    const uint8_t *p = g_sdat_buf + info_off + e;
                    g_banks[i].valid   = 1;
                    g_banks[i].file_id = rd16(p + 0u);
                    g_banks[i].wars[0] = rd16(p + 4u);
                    g_banks[i].wars[1] = rd16(p + 6u);
                    g_banks[i].wars[2] = rd16(p + 8u);
                    g_banks[i].wars[3] = rd16(p + 10u);
                }
            }
        }

        if (war_off && info_off + war_off + 4u <= fsize) {
            const uint8_t *tbl = g_sdat_buf + info_off + war_off;
            uint32_t cnt = rd32(tbl);
            if (cnt > MAX_WARS) cnt = MAX_WARS;
            g_war_count = cnt;
            for (i = 0; i < cnt; i++) {
                uint32_t e = rd32(tbl + 4u + i * 4u);
                if (e && info_off + e + 4u <= fsize) {
                    uint16_t fid = rd16(g_sdat_buf + info_off + e);
                    uint32_t sz = 0;
                    const uint8_t *swar = get_fat_file(fid, &sz);
                    if (swar && sz >= 0x3Cu && memcmp(swar, "SWAR", 4) == 0) {
                        uint32_t sc = rd32(swar + 0x38u);
                        g_wars[i].valid      = 1;
                        g_wars[i].file_id    = fid;
                        g_wars[i].swav_count = sc;
                        g_wars[i].swavs      = (DecodedSwav *)calloc(sc, sizeof(DecodedSwav));
                        g_swav_total += sc;
                    }
                }
            }
        }

        if (strm_off && info_off + strm_off + 4u <= fsize) {
            g_strm_count = rd32(g_sdat_buf + info_off + strm_off);
        }
    }

    return 1;
}

/* ---- Lazy SWAV Decoder (PCM8, PCM16, DS IMA-ADPCM) ---- */

static const DecodedSwav *get_decoded_swav(uint16_t war_id, uint16_t swav_id) {
    WarInfo *war;
    DecodedSwav *ds;
    uint32_t swar_sz = 0;
    const uint8_t *swar;
    uint32_t woff;
    uint8_t wtype, loop;
    uint16_t rate, loop_words;
    uint32_t nonloop_words, data_bytes;
    const uint8_t *src;

    if (war_id >= g_war_count || !g_wars[war_id].valid || !g_wars[war_id].swavs) {
        return 0;
    }
    war = &g_wars[war_id];
    if (swav_id >= war->swav_count) {
        return 0;
    }
    ds = &war->swavs[swav_id];
    if (ds->decoded) {
        return ds->pcm ? ds : 0;
    }
    ds->decoded = 1;

    swar = get_fat_file(war->file_id, &swar_sz);
    if (!swar || 0x3Cu + (uint32_t)swav_id * 4u + 4u > swar_sz) {
        return 0;
    }
    woff = rd32(swar + 0x3Cu + (uint32_t)swav_id * 4u);
    if (woff + 12u > swar_sz) {
        return 0;
    }

    wtype         = swar[woff + 0u];
    loop          = swar[woff + 1u];
    rate          = rd16(swar + woff + 2u);
    loop_words    = rd16(swar + woff + 6u);
    nonloop_words = rd32(swar + woff + 8u);
    data_bytes    = ((uint32_t)loop_words + nonloop_words) * 4u;
    if (woff + 12u + data_bytes > swar_sz) {
        data_bytes = swar_sz - (woff + 12u);
    }
    if (data_bytes == 0u || rate == 0u) {
        return 0;
    }
    src = swar + woff + 12u;

    ds->sample_rate = (uint32_t)rate;
    ds->loop = loop ? 1u : 0u;

    if (wtype == 0u) {
        /* Signed PCM8 */
        uint32_t n = data_bytes;
        uint32_t i;
        ds->pcm = (int16_t *)malloc(n * sizeof(int16_t));
        if (!ds->pcm) return 0;
        for (i = 0; i < n; i++) {
            ds->pcm[i] = (int16_t)((int8_t)src[i]) * 256;
        }
        ds->num_samples = n;
        ds->loop_start  = (uint32_t)loop_words * 4u;
        ds->loop_end    = n;
    } else if (wtype == 1u) {
        /* Signed PCM16 LE */
        uint32_t n = data_bytes / 2u;
        uint32_t i;
        ds->pcm = (int16_t *)malloc(n * sizeof(int16_t));
        if (!ds->pcm) return 0;
        for (i = 0; i < n; i++) {
            ds->pcm[i] = rds16(src + i * 2u);
        }
        ds->num_samples = n;
        ds->loop_start  = (uint32_t)loop_words * 2u;
        ds->loop_end    = n;
    } else if (wtype == 2u) {
        /* DS IMA-ADPCM */
        if (data_bytes <= 4u) return 0;
        int32_t val = (int32_t)rds16(src + 0u);
        int32_t idx = (int32_t)src[2];
        if (idx < 0) idx = 0;
        if (idx > 88) idx = 88;
        uint32_t nib_bytes = data_bytes - 4u;
        uint32_t n = nib_bytes * 2u;
        uint32_t i;
        ds->pcm = (int16_t *)malloc(n * sizeof(int16_t));
        if (!ds->pcm) return 0;
        for (i = 0; i < nib_bytes; i++) {
            uint8_t byte = src[4u + i];
            int half;
            for (half = 0; half < 2; half++) {
                uint8_t nib = (half == 0) ? (byte & 0x0Fu) : ((byte >> 4) & 0x0Fu);
                int32_t step = (int32_t)kAdpcmStepTable[idx];
                int32_t diff = step >> 3;
                if (nib & 1u) diff += step >> 2;
                if (nib & 2u) diff += step >> 1;
                if (nib & 4u) diff += step;
                if (nib & 8u) val -= diff;
                else          val += diff;
                if (val >  32767) val =  32767;
                if (val < -32767) val = -32767;
                idx += kAdpcmIndexTable[nib & 7u];
                if (idx < 0)  idx = 0;
                if (idx > 88) idx = 88;
                ds->pcm[i * 2u + (uint32_t)half] = (int16_t)val;
            }
        }
        ds->num_samples = n;
        ds->loop_start  = (loop_words > 0u) ? ((uint32_t)(loop_words - 1u) * 8u) : 0u;
        ds->loop_end    = n;
    } else {
        return 0;
    }

    if (ds->loop_start >= ds->loop_end) {
        ds->loop_start = 0u;
    }
    return ds;
}

/* ---- SBNK Instrument Resolution ---- */

static int parse_inst_param(const BankInfo *bnk, uint8_t type, const uint8_t *p, ResolvedInst *out) {
    if (type < 1u || type > 4u) {
        return 0;
    }
    uint16_t swav = rd16(p + 0u);
    uint16_t war_slot = rd16(p + 2u);
    out->type     = (type == 4u) ? 1u : type;
    out->swav_id  = swav;
    out->war_id   = (war_slot < 4u) ? bnk->wars[war_slot] : 0xFFFFu;
    out->orig_key = p[4];
    out->attack   = p[5];
    out->decay    = p[6];
    out->sustain  = p[7];
    out->release  = p[8];
    out->pan      = p[9];
    return 1;
}

static int resolve_instrument(uint16_t bank_id, uint16_t prg, uint8_t key, ResolvedInst *out) {
    uint32_t sbnk_sz = 0;
    const uint8_t *sbnk;
    uint32_t count, rec;
    uint8_t ftype;
    uint16_t foff;

    if (bank_id >= g_bank_count || !g_banks[bank_id].valid) {
        return 0;
    }
    sbnk = get_fat_file(g_banks[bank_id].file_id, &sbnk_sz);
    if (!sbnk || sbnk_sz < 0x3Cu) {
        return 0;
    }
    count = rd32(sbnk + 0x38u);
    if (prg >= count || 0x3Cu + (uint32_t)prg * 4u + 4u > sbnk_sz) {
        return 0;
    }
    rec = rd32(sbnk + 0x3Cu + (uint32_t)prg * 4u);
    ftype = (uint8_t)(rec & 0xFFu);
    foff  = (uint16_t)((rec >> 8) & 0xFFFFu);
    if (ftype == 0u || foff >= sbnk_sz) {
        return 0;
    }

    if (ftype >= 1u && ftype <= 4u) {
        if ((uint32_t)foff + 10u > sbnk_sz) return 0;
        return parse_inst_param(&g_banks[bank_id], ftype, sbnk + foff, out);
    }

    if (ftype == 0x10u) {
        /* Drum Set */
        if ((uint32_t)foff + 2u > sbnk_sz) return 0;
        uint8_t min_k = sbnk[foff + 0u];
        uint8_t max_k = sbnk[foff + 1u];
        if (key < min_k || key > max_k) return 0;
        uint32_t entry_off = (uint32_t)foff + 2u + (uint32_t)(key - min_k) * 12u;
        if (entry_off + 12u > sbnk_sz) return 0;
        uint8_t sub_type = sbnk[entry_off + 0u];
        return parse_inst_param(&g_banks[bank_id], sub_type, sbnk + entry_off + 2u, out);
    }

    if (ftype == 0x11u) {
        /* Key Split (up to 8 regions) */
        int r, sel = -1;
        if ((uint32_t)foff + 8u > sbnk_sz) return 0;
        for (r = 0; r < 8; r++) {
            uint8_t upper = sbnk[foff + (uint32_t)r];
            if (upper == 0u) break;
            if (key <= upper) {
                sel = r;
                break;
            }
        }
        if (sel < 0) return 0;
        uint32_t entry_off = (uint32_t)foff + 8u + (uint32_t)sel * 12u;
        if (entry_off + 12u > sbnk_sz) return 0;
        uint8_t sub_type = sbnk[entry_off + 0u];
        return parse_inst_param(&g_banks[bank_id], sub_type, sbnk + entry_off + 2u, out);
    }

    return 0;
}

/* ---- Voice Allocation & Note Triggering ---- */

static void release_player_voices(int slot, int immediate) {
    int i;
    for (i = 0; i < MAX_VOICES; i++) {
        if (g_voices[i].active && g_voices[i].player_slot == slot) {
            if (immediate) {
                /* Fast de-click fade over next sub-block instead of hard zero cut */
                g_voices[i].stopping = 1;
                g_voices[i].released = 1;
                g_voices[i].player_slot = -1;
            } else {
                g_voices[i].released = 1;
                g_voices[i].env_stage = ENV_RELEASE;
            }
        }
    }
}

static int alloc_voice(uint8_t prio) {
    int i;
    int best = -1;
    int best_score = 0x7FFFFFFF;
    for (i = 0; i < MAX_VOICES; i++) {
        if (!g_voices[i].active) {
            return i;
        }
    }
    /* Steal stopping voice first, then releasing voice, then lowest priority / oldest */
    for (i = 0; i < MAX_VOICES; i++) {
        int tier = g_voices[i].stopping ? 0 : ((g_voices[i].env_stage == ENV_RELEASE) ? 500 : 1000);
        int score = tier + (int)g_voices[i].prio;
        if (score < best_score || (score == best_score && best >= 0 && g_voices[i].age < g_voices[best].age)) {
            best_score = score;
            best = i;
        }
    }
    if (best >= 0 && !g_voices[best].stopping && g_voices[best].env_stage != ENV_RELEASE && g_voices[best].prio > prio) {
        return -1;
    }
    return best;
}

static void trigger_note(int slot, int tidx, uint8_t raw_key, uint8_t vel, int32_t dur) {
    SeqPlayer *pl = &g_players[slot];
    SeqTrack  *tr = &pl->tracks[tidx];
    int key_i = (int)raw_key + (int)tr->transpose;
    ResolvedInst inst;
    const DecodedSwav *swav = 0;
    int vi;
    Voice *v;

    if (key_i < 0) key_i = 0;
    if (key_i > 127) key_i = 127;
    uint8_t key = (uint8_t)key_i;

    /* Tie mode: update existing active voice on this track instead of spawning new one */
    if (tr->tie) {
        int i;
        for (i = 0; i < MAX_VOICES; i++) {
            if (g_voices[i].active && g_voices[i].player_slot == slot &&
                g_voices[i].track_idx == tidx && !g_voices[i].released) {
                g_voices[i].key = key;
                g_voices[i].vel = vel;
                g_voices[i].dur_ticks = -1;
                return;
            }
        }
    }

    if (!resolve_instrument(pl->bank_id, tr->prg, key, &inst)) {
        return;
    }
    if (inst.type == 1u) {
        swav = get_decoded_swav(inst.war_id, inst.swav_id);
        if (!swav || !swav->pcm || swav->num_samples == 0u) {
            return;
        }
    }

    vi = alloc_voice(tr->prio);
    if (vi < 0) return;
    v = &g_voices[vi];
    memset(v, 0, sizeof(*v));

    v->active      = 1;
    v->player_slot = slot;
    v->track_idx   = tidx;
    v->age         = g_voice_age++;
    v->prio        = tr->prio;
    v->type        = inst.type;
    v->key         = key;
    v->orig_key    = inst.orig_key;
    v->vel         = vel;
    v->inst_pan    = inst.pan;
    v->duty        = (uint8_t)(inst.swav_id & 7u);
    v->lfsr        = 0x7FFFu;
    v->swav        = swav;
    v->dur_ticks   = tr->tie ? -1 : dur;

    {
        uint8_t atk = (tr->ovr_atk >= 0) ? (uint8_t)tr->ovr_atk : inst.attack;
        uint8_t dec = (tr->ovr_dec >= 0) ? (uint8_t)tr->ovr_dec : inst.decay;
        uint8_t sus = (tr->ovr_sus >= 0) ? (uint8_t)tr->ovr_sus : inst.sustain;
        uint8_t rel = (tr->ovr_rel >= 0) ? (uint8_t)tr->ovr_rel : inst.release;

        v->atk_coeff = snd_attack_coeff(atk);
        v->dec_step  = snd_decay_step(dec);
        v->sus_val   = (int32_t)snd_db_sq((int)sus) << 7;
        v->rel_step  = snd_decay_step(rel);
        v->env_stage = ENV_ATTACK;
        v->env_val   = -92544; /* -723 << 7 */
        if (v->atk_coeff == 0) {
            v->env_val = 0;
            v->env_stage = ENV_DECAY;
        }
    }

    v->mod_delay_cnt = tr->mod_delay;
    v->mod_phase = 0;

    /* Portamento / sweep pitch */
    if (tr->porta_on || tr->sweep_pitch != 0) {
        float diff = 0.0f;
        if (tr->porta_on) {
            diff = (float)((int)tr->porta_key - (int)key);
        }
        diff += (float)tr->sweep_pitch / 64.0f;
        int ptime = (tr->porta_time > 0u) ? (int)tr->porta_time : (dur > 0 ? dur : 1);
        v->porta_cur  = diff;
        v->porta_step = (ptime > 0) ? (-diff / (float)ptime) : 0.0f;
    }
    tr->porta_key = key;
}

/* ---- SSEQ / SSAR Bytecode Stepper ---- */

static inline uint32_t read_varlen(const uint8_t *base, uint32_t len, uint32_t *pc) {
    uint32_t v = 0;
    int i;
    for (i = 0; i < 4 && *pc < len; i++) {
        uint8_t b = base[(*pc)++];
        v = (v << 7) | (uint32_t)(b & 0x7Fu);
        if ((b & 0x80u) == 0u) break;
    }
    return v;
}

static inline int16_t *get_var_ptr(SeqPlayer *pl, uint8_t idx) {
    if (idx < 16u) return &pl->vars[idx];
    if (idx < 32u) return &g_global_vars[idx - 16u];
    return 0;
}

static void init_track(SeqTrack *tr, uint32_t pc) {
    memset(tr, 0, sizeof(*tr));
    tr->active     = 1;
    tr->pc         = pc;
    tr->vol        = 127;
    tr->expr       = 127;
    tr->pan        = 64;
    tr->bend_range = 2;
    tr->prio       = 64;
    tr->mod_range  = 1;
    tr->mod_speed  = 16;
    tr->porta_key  = 60;
    tr->ovr_atk = tr->ovr_dec = tr->ovr_sus = tr->ovr_rel = -1;
    tr->cmp_flag   = 1;
}

static int exec_track_cmd(int slot, int tidx, int has_override, int32_t override_arg, int skip_exec) {
    SeqPlayer *pl = &g_players[slot];
    SeqTrack  *tr = &pl->tracks[tidx];
    const uint8_t *base = pl->base;
    uint32_t len = pl->base_len;
    uint8_t op;

    if (tr->pc >= len) {
        tr->active = 0;
        return 0;
    }
    op = base[tr->pc++];

    /* Note On (0x00..0x7F) */
    if (op < 0x80u) {
        if (tr->pc >= len) { tr->active = 0; return 0; }
        uint8_t vel = base[tr->pc++];
        int32_t dur = has_override ? override_arg : (int32_t)read_varlen(base, len, &tr->pc);
        if (dur < 0) dur = 0;
        if (!skip_exec) {
            trigger_note(slot, tidx, op, vel, dur);
            if (tr->note_wait) {
                tr->wait = dur;
                return 0;
            }
        }
        return 1;
    }

    switch (op) {
        case 0x80u: { /* Rest / Wait */
            int32_t w = has_override ? override_arg : (int32_t)read_varlen(base, len, &tr->pc);
            if (!skip_exec) {
                tr->wait = (w > 0) ? w : 0;
                if (tr->wait > 0) return 0;
            }
            return 1;
        }
        case 0x81u: { /* Program Change */
            uint32_t p = has_override ? (uint32_t)override_arg : read_varlen(base, len, &tr->pc);
            if (!skip_exec) tr->prg = (uint16_t)(p & 0x3FFFu);
            return 1;
        }
        case 0x93u: { /* Open Track */
            if (tr->pc + 4u > len) { tr->active = 0; return 0; }
            uint8_t tn = base[tr->pc++];
            uint32_t off = rd24(base + tr->pc);
            tr->pc += 3u;
            if (!skip_exec && tn < MAX_TRACKS && off < len) {
                init_track(&pl->tracks[tn], off);
            }
            return 1;
        }
        case 0x94u: { /* Jump */
            if (tr->pc + 3u > len) { tr->active = 0; return 0; }
            uint32_t off = rd24(base + tr->pc);
            tr->pc += 3u;
            if (!skip_exec && off < len) {
                tr->pc = off;
            }
            return 1;
        }
        case 0x95u: { /* Call */
            if (tr->pc + 3u > len) { tr->active = 0; return 0; }
            uint32_t off = rd24(base + tr->pc);
            tr->pc += 3u;
            if (!skip_exec && off < len && tr->call_depth < 4) {
                tr->call_stack[tr->call_depth++] = tr->pc;
                tr->pc = off;
            }
            return 1;
        }
        case 0xA0u: { /* Random arg prefix */
            if (tr->pc + 1u > len) { tr->active = 0; return 0; }
            uint32_t save_pc = tr->pc;
            uint8_t sub_op = base[tr->pc];
            /* Peek how many extra prefix bytes sub_op has before the random arg */
            uint32_t arg_off = save_pc + 1u;
            if (sub_op < 0x80u) arg_off += 1u; /* vel byte */
            else if (sub_op >= 0xB0u && sub_op <= 0xBDu) arg_off += 1u; /* var id */
            if (arg_off + 4u > len) { tr->active = 0; return 0; }
            int16_t mn = rds16(base + arg_off);
            int16_t mx = rds16(base + arg_off + 2u);
            int32_t span = (int32_t)mx - (int32_t)mn;
            int32_t val = mn + (span > 0 ? (int32_t)(snd_rand() % (uint32_t)(span + 1)) : 0);
            int cont = exec_track_cmd(slot, tidx, 1, val, skip_exec);
            tr->pc = arg_off + 4u;
            return cont;
        }
        case 0xA1u: { /* From-Var arg prefix */
            if (tr->pc + 1u > len) { tr->active = 0; return 0; }
            uint32_t save_pc = tr->pc;
            uint8_t sub_op = base[tr->pc];
            uint32_t arg_off = save_pc + 1u;
            if (sub_op < 0x80u) arg_off += 1u;
            else if (sub_op >= 0xB0u && sub_op <= 0xBDu) arg_off += 1u;
            if (arg_off + 1u > len) { tr->active = 0; return 0; }
            int16_t *vp = get_var_ptr(pl, base[arg_off]);
            int32_t val = vp ? (int32_t)*vp : 0;
            int cont = exec_track_cmd(slot, tidx, 1, val, skip_exec);
            tr->pc = arg_off + 1u;
            return cont;
        }
        case 0xA2u: { /* Conditional If prefix */
            return exec_track_cmd(slot, tidx, 0, 0, skip_exec || !tr->cmp_flag);
        }
        case 0xB0u: case 0xB1u: case 0xB2u: case 0xB3u:
        case 0xB4u: case 0xB5u: case 0xB6u:
        case 0xB8u: case 0xB9u: case 0xBAu: case 0xBBu: case 0xBCu: case 0xBDu: {
            if (tr->pc >= len) { tr->active = 0; return 0; }
            uint8_t vid = base[tr->pc++];
            int32_t arg;
            if (has_override) {
                arg = override_arg;
            } else {
                if (tr->pc + 2u > len) { tr->active = 0; return 0; }
                arg = (int32_t)rds16(base + tr->pc);
                tr->pc += 2u;
            }
            if (!skip_exec) {
                int16_t *vp = get_var_ptr(pl, vid);
                if (vp) {
                    switch (op) {
                        case 0xB0u: *vp = (int16_t)arg; break;
                        case 0xB1u: *vp = (int16_t)(*vp + arg); break;
                        case 0xB2u: *vp = (int16_t)(*vp - arg); break;
                        case 0xB3u: *vp = (int16_t)(*vp * arg); break;
                        case 0xB4u: if (arg != 0) *vp = (int16_t)(*vp / arg); break;
                        case 0xB5u: *vp = (arg >= 0) ? (int16_t)(*vp << arg) : (int16_t)(*vp >> (-arg)); break;
                        case 0xB6u: {
                            int32_t a = arg < 0 ? -arg : arg;
                            int32_t r = (a > 0) ? (int32_t)(snd_rand() % (uint32_t)(a + 1)) : 0;
                            *vp = (int16_t)(arg < 0 ? -r : r);
                            break;
                        }
                        case 0xB8u: tr->cmp_flag = (*vp == arg); break;
                        case 0xB9u: tr->cmp_flag = (*vp >= arg); break;
                        case 0xBAu: tr->cmp_flag = (*vp >  arg); break;
                        case 0xBBu: tr->cmp_flag = (*vp <= arg); break;
                        case 0xBCu: tr->cmp_flag = (*vp <  arg); break;
                        case 0xBDu: tr->cmp_flag = (*vp != arg); break;
                        default: break;
                    }
                }
            }
            return 1;
        }
        /* 1-byte parameter commands (0xC0..0xD6) */
        case 0xC0u: case 0xC1u: case 0xC2u: case 0xC3u: case 0xC4u:
        case 0xC5u: case 0xC6u: case 0xC7u: case 0xC8u: case 0xC9u:
        case 0xCAu: case 0xCBu: case 0xCCu: case 0xCDu: case 0xCEu:
        case 0xCFu: case 0xD0u: case 0xD1u: case 0xD2u: case 0xD3u:
        case 0xD4u: case 0xD5u: case 0xD6u: {
            int32_t a;
            if (has_override) {
                a = override_arg;
            } else {
                if (tr->pc >= len) { tr->active = 0; return 0; }
                a = (int32_t)base[tr->pc++];
            }
            if (!skip_exec) {
                switch (op) {
                    case 0xC0u: tr->pan = (uint8_t)(a & 0x7F); break;
                    case 0xC1u: tr->vol = (uint8_t)(a & 0x7F); break;
                    case 0xC2u: pl->master_vol = (uint8_t)(a & 0x7F); break;
                    case 0xC3u: tr->transpose = (int8_t)(uint8_t)a; break;
                    case 0xC4u: tr->pitch_bend = (int8_t)(uint8_t)a; break;
                    case 0xC5u: tr->bend_range = (uint8_t)a; break;
                    case 0xC6u: tr->prio = (uint8_t)a; break;
                    case 0xC7u: tr->note_wait = (uint8_t)(a ? 1 : 0); break;
                    case 0xC8u: {
                        uint8_t new_tie = (uint8_t)(a ? 1 : 0);
                        if (tr->tie && !new_tie) {
                            int i;
                            for (i = 0; i < MAX_VOICES; i++) {
                                if (g_voices[i].active && g_voices[i].player_slot == slot &&
                                    g_voices[i].track_idx == tidx) {
                                    g_voices[i].released = 1;
                                    g_voices[i].env_stage = ENV_RELEASE;
                                }
                            }
                        }
                        tr->tie = new_tie;
                        break;
                    }
                    case 0xC9u: tr->porta_key = (uint8_t)(a & 0x7F); tr->porta_on = 1; break;
                    case 0xCAu: tr->mod_depth = (uint8_t)a; break;
                    case 0xCBu: tr->mod_speed = (uint8_t)a; break;
                    case 0xCCu: tr->mod_type  = (uint8_t)(a & 3); break;
                    case 0xCDu: tr->mod_range = (uint8_t)a; break;
                    case 0xCEu: tr->porta_on  = (uint8_t)(a ? 1 : 0); break;
                    case 0xCFu: tr->porta_time = (uint8_t)a; break;
                    case 0xD0u: tr->ovr_atk = (a <= 127) ? (int16_t)a : -1; break;
                    case 0xD1u: tr->ovr_dec = (a <= 127) ? (int16_t)a : -1; break;
                    case 0xD2u: tr->ovr_sus = (a <= 127) ? (int16_t)a : -1; break;
                    case 0xD3u: tr->ovr_rel = (a <= 127) ? (int16_t)a : -1; break;
                    case 0xD4u:
                        if (tr->loop_depth < 4) {
                            tr->loop_pc[tr->loop_depth]  = tr->pc;
                            tr->loop_cnt[tr->loop_depth] = (uint8_t)a;
                            tr->loop_depth++;
                        }
                        break;
                    case 0xD5u: tr->expr = (uint8_t)(a & 0x7F); break;
                    case 0xD6u: break; /* print var */
                    default: break;
                }
            }
            return 1;
        }
        /* 2-byte parameter commands */
        case 0xE0u: case 0xE1u: case 0xE3u: {
            int32_t a;
            if (has_override) {
                a = override_arg;
            } else {
                if (tr->pc + 2u > len) { tr->active = 0; return 0; }
                a = (op == 0xE3u) ? (int32_t)rds16(base + tr->pc) : (int32_t)rd16(base + tr->pc);
                tr->pc += 2u;
            }
            if (!skip_exec) {
                if (op == 0xE0u) tr->mod_delay = (uint16_t)a;
                else if (op == 0xE1u) pl->tempo = (a > 0) ? (uint16_t)a : 120u;
                else if (op == 0xE3u) tr->sweep_pitch = (int16_t)a;
            }
            return 1;
        }
        case 0xFCu: { /* Loop End */
            if (!skip_exec && tr->loop_depth > 0) {
                int d = tr->loop_depth - 1;
                if (tr->loop_cnt[d] == 0u) {
                    tr->pc = tr->loop_pc[d];
                } else if (tr->loop_cnt[d] > 1u) {
                    tr->loop_cnt[d]--;
                    tr->pc = tr->loop_pc[d];
                } else {
                    tr->loop_depth--;
                }
            }
            return 1;
        }
        case 0xFDu: { /* Return */
            if (!skip_exec && tr->call_depth > 0) {
                tr->pc = tr->call_stack[--tr->call_depth];
            }
            return 1;
        }
        case 0xFEu: { /* Allocate Tracks */
            if (tr->pc + 2u > len) { tr->active = 0; return 0; }
            tr->pc += 2u;
            return 1;
        }
        case 0xFFu: { /* Track End */
            if (!skip_exec) {
                tr->active = 0;
                return 0;
            }
            return 1;
        }
        default:
            return 1;
    }
}

static void step_192hz_tick(void) {
    int s, t, i;
    g_total_192hz_ticks++;

    /* 1. Step 59.8261 Hz volume fades cleanly from the 192 Hz clock */
    g_fade_accum += 59.826098 / 192.0;
    int do_fade = 0;
    if (g_fade_accum >= 1.0) {
        g_fade_accum -= 1.0;
        do_fade = 1;
    }

    for (s = 0; s < MAX_SEQ_SLOTS; s++) {
        SeqPlayer *pl = &g_players[s];
        if (!pl->active || pl->paused) continue;

        if (do_fade && pl->ext_vol_frames > 0) {
            pl->ext_vol += (pl->ext_vol_target - pl->ext_vol) / (float)pl->ext_vol_frames;
            pl->ext_vol_frames--;
            if (pl->ext_vol_frames <= 0) {
                pl->ext_vol = pl->ext_vol_target;
                if (pl->stop_fade) {
                    release_player_voices(s, 0);
                    pl->active = 0;
                    continue;
                }
            }
        }

        pl->tempo_acc += (uint32_t)pl->tempo;
        while (pl->tempo_acc >= 240u) {
            int any_track = 0;
            pl->tempo_acc -= 240u;

            /* Step note gate durations for voices belonging to this player */
            for (i = 0; i < MAX_VOICES; i++) {
                Voice *v = &g_voices[i];
                if (v->active && v->player_slot == s && !v->released && v->dur_ticks >= 0) {
                    v->dur_ticks--;
                    if (v->dur_ticks <= 0) {
                        v->released = 1;
                        v->env_stage = ENV_RELEASE;
                    }
                }
            }

            /* Step all active tracks */
            for (t = 0; t < MAX_TRACKS; t++) {
                SeqTrack *tr = &pl->tracks[t];
                if (!tr->active) continue;
                if (tr->wait > 0) {
                    tr->wait--;
                }
                int guard = 0;
                while (tr->active && tr->wait <= 0 && guard++ < 128) {
                    if (!exec_track_cmd(s, t, 0, 0, 0)) {
                        break;
                    }
                }
                if (tr->active) {
                    any_track = 1;
                }
            }

            if (!any_track) {
                /* All tracks ended; release any lingering voices and free player slot
                 * so NNS_SndPlayerCountPlayingSeq* reports 0 cleanly! */
                release_player_voices(s, 0);
                pl->active = 0;
                break;
            }
        }
    }

    /* 2. Step voice ADSR envelopes, LFO modulation, and portamento at 192 Hz */
    for (i = 0; i < MAX_VOICES; i++) {
        Voice *v = &g_voices[i];
        if (!v->active) continue;
        SeqPlayer *pl = (v->player_slot >= 0 && v->player_slot < MAX_SEQ_SLOTS) ? &g_players[v->player_slot] : 0;
        if (pl && pl->active && pl->paused) continue;

        switch (v->env_stage) {
            case ENV_ATTACK:
                v->env_val = (v->env_val * v->atk_coeff) >> 8;
                if (v->env_val >= -128 || v->atk_coeff == 0) {
                    v->env_val = 0;
                    v->env_stage = ENV_DECAY;
                }
                break;
            case ENV_DECAY:
                v->env_val -= v->dec_step;
                if (v->env_val <= v->sus_val) {
                    v->env_val = v->sus_val;
                    v->env_stage = ENV_SUSTAIN;
                }
                break;
            case ENV_SUSTAIN:
                break;
            case ENV_RELEASE:
                v->env_val -= v->rel_step;
                if (v->env_val <= -92544) {
                    v->env_val = -92544;
                    v->active = 0;
                }
                break;
        }

        if (pl && v->track_idx >= 0 && v->track_idx < MAX_TRACKS) {
            SeqTrack *tr = &pl->tracks[v->track_idx];
            if (v->mod_delay_cnt > 0u) {
                v->mod_delay_cnt--;
            } else if (tr->mod_depth > 0u) {
                v->mod_phase += (uint32_t)tr->mod_speed;
            }
        }

        if (v->porta_step != 0.0f) {
            float prev = v->porta_cur;
            v->porta_cur += v->porta_step;
            if ((prev > 0.0f && v->porta_cur <= 0.0f) || (prev < 0.0f && v->porta_cur >= 0.0f)) {
                v->porta_cur = 0.0f;
                v->porta_step = 0.0f;
            }
        }
    }
}

/* ---- Public Playback & Control API ---- */

static int alloc_player_slot(int player_no, int is_seqarc, int arc_or_seq, int sub_idx) {
    int i;
    /* BGM/Jingle players (0..3) have maxSeq=1: stop previous sequence on same playerNo */
    if (player_no < 4) {
        for (i = 0; i < MAX_SEQ_SLOTS; i++) {
            if (g_players[i].active && g_players[i].player_no == player_no) {
                release_player_voices(i, 1);
                g_players[i].active = 0;
            }
        }
    } else {
        /* For SFX players (>=4), deduplicate exact same (arc, idx) so continuous SFX
         * like pencil scratch (0, 13) never stack, and cap same playerNo to 2 voices. */
        int same_ply = 0;
        int oldest_same = -1;
        for (i = 0; i < MAX_SEQ_SLOTS; i++) {
            if (!g_players[i].active) continue;
            if (g_players[i].is_seqarc == is_seqarc &&
                g_players[i].seq_no == arc_or_seq &&
                g_players[i].sub_idx == sub_idx) {
                release_player_voices(i, 1);
                g_players[i].active = 0;
                continue;
            }
            if (g_players[i].player_no == player_no) {
                same_ply++;
                if (oldest_same < 0 || g_players[i].handle < g_players[oldest_same].handle) {
                    oldest_same = i;
                }
            }
        }
        if (same_ply >= 2 && oldest_same >= 0) {
            release_player_voices(oldest_same, 0);
            g_players[oldest_same].active = 0;
        }
    }

    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (!g_players[i].active) return i;
    }
    /* Steal oldest SFX slot if full */
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].player_no >= 4) {
            release_player_voices(i, 1);
            g_players[i].active = 0;
            return i;
        }
    }
    return -1;
}

static uint32_t start_sequence_internal(int is_seqarc, int seq_no, int sub_idx,
                                        const uint8_t *base, uint32_t base_len, uint32_t start_pc,
                                        uint16_t bank_id, uint8_t vol, int player_no) {
    int slot = alloc_player_slot(player_no, is_seqarc, seq_no, sub_idx);
    SeqPlayer *pl;
    if (slot < 0 || !base || start_pc >= base_len) {
        return 0u;
    }
    pl = &g_players[slot];
    memset(pl, 0, sizeof(*pl));
    pl->active      = 1;
    pl->handle      = ((g_handle_gen++ & 0xFFFFFFu) << 8) | (uint32_t)(slot + 1);
    pl->is_seqarc   = is_seqarc;
    pl->seq_no      = seq_no;
    pl->sub_idx     = sub_idx;
    pl->player_no   = player_no;
    pl->bank_id     = bank_id;
    pl->base        = base;
    pl->base_len    = base_len;
    pl->tempo       = 120u;
    pl->seq_vol     = vol;
    pl->master_vol  = 127u;
    pl->ext_vol     = 127.0f;
    pl->ext_vol_target = 127.0f;
    memset(pl->vars, -1, sizeof(pl->vars));
    init_track(&pl->tracks[0], start_pc);
    return pl->handle;
}

uint32_t audio_sdat_start_seq(int seq_no) {
    uint32_t sz = 0;
    const uint8_t *sseq;
    uint32_t data_off;
    if (!g_sdat_buf || seq_no < 0 || (uint32_t)seq_no >= g_seq_count || !g_seqs[seq_no].valid) {
        return 0u;
    }
    sseq = get_fat_file(g_seqs[seq_no].file_id, &sz);
    if (!sseq || sz < 0x1Cu || memcmp(sseq, "SSEQ", 4) != 0) {
        return 0u;
    }
    data_off = rd32(sseq + 0x18u);
    if (data_off >= sz) return 0u;
    return start_sequence_internal(
        0, seq_no, 0,
        sseq + data_off, sz - data_off, 0u,
        g_seqs[seq_no].bank_id, g_seqs[seq_no].vol, (int)g_seqs[seq_no].player_no
    );
}

uint32_t audio_sdat_start_seqarc(int arc_no, int idx) {
    uint32_t sz = 0;
    const uint8_t *ssar;
    uint32_t data_off, sub_count, entry_off, soff;
    uint16_t bank_id;
    uint8_t vol, ply;

    if (!g_sdat_buf || arc_no < 0 || (uint32_t)arc_no >= g_seqarc_count || !g_seqarcs[arc_no].valid) {
        return 0u;
    }
    ssar = get_fat_file(g_seqarcs[arc_no].file_id, &sz);
    if (!ssar || sz < 0x20u || memcmp(ssar, "SSAR", 4) != 0) {
        return 0u;
    }
    data_off  = rd32(ssar + 0x18u);
    sub_count = rd32(ssar + 0x1Cu);
    if (idx < 0 || (uint32_t)idx >= sub_count) return 0u;
    entry_off = 0x20u + (uint32_t)idx * 12u;
    if (entry_off + 12u > sz || data_off >= sz) return 0u;

    soff    = rd32(ssar + entry_off + 0u);
    bank_id = rd16(ssar + entry_off + 4u);
    vol     = ssar[entry_off + 6u];
    ply     = ssar[entry_off + 9u];
    if (soff == 0xFFFFFFFFu || data_off + soff >= sz) {
        return 0u;
    }
    return start_sequence_internal(
        1, arc_no, idx,
        ssar + data_off, sz - data_off, soff,
        bank_id, vol, (int)ply
    );
}

static SeqPlayer *find_player_by_handle(uint32_t handle) {
    if (handle == 0u) return 0;
    uint32_t slot = (handle & 0xFFu) - 1u;
    if (slot >= MAX_SEQ_SLOTS) return 0;
    if (!g_players[slot].active || g_players[slot].handle != handle) return 0;
    return &g_players[slot];
}

void audio_sdat_stop_by_player(int player_no, int fade_frames) {
    int i;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active && g_players[i].player_no == player_no) {
            if (fade_frames <= 0) {
                release_player_voices(i, 0);
                g_players[i].active = 0;
            } else {
                g_players[i].ext_vol_target = 0.0f;
                g_players[i].ext_vol_frames = fade_frames;
                g_players[i].stop_fade = 1;
            }
        }
    }
}

void audio_sdat_stop_by_seqarc_idx(int arc_no, int idx, int fade_frames) {
    int i;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active && g_players[i].is_seqarc &&
            g_players[i].seq_no == arc_no && g_players[i].sub_idx == idx) {
            if (fade_frames <= 0) {
                release_player_voices(i, 0);
                g_players[i].active = 0;
            } else {
                g_players[i].ext_vol_target = 0.0f;
                g_players[i].ext_vol_frames = fade_frames;
                g_players[i].stop_fade = 1;
            }
        }
    }
}

void audio_sdat_pause_by_player(int player_no, int paused) {
    int i;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active && g_players[i].player_no == player_no) {
            g_players[i].paused = paused ? 1 : 0;
        }
    }
}

void audio_sdat_set_volume(uint32_t handle, int volume) {
    SeqPlayer *pl = find_player_by_handle(handle);
    if (!pl) return;
    if (volume < 0) volume = 0;
    if (volume > 127) volume = 127;
    pl->ext_vol = (float)volume;
    pl->ext_vol_target = (float)volume;
    pl->ext_vol_frames = 0;
}

void audio_sdat_move_volume(uint32_t handle, int target_volume, int frames) {
    SeqPlayer *pl = find_player_by_handle(handle);
    if (!pl) return;
    if (target_volume < 0) target_volume = 0;
    if (target_volume > 127) target_volume = 127;
    if (frames <= 0) {
        pl->ext_vol = (float)target_volume;
        pl->ext_vol_target = (float)target_volume;
        pl->ext_vol_frames = 0;
    } else {
        pl->ext_vol_target = (float)target_volume;
        pl->ext_vol_frames = frames;
    }
}

void audio_sdat_set_track_pitch(uint32_t handle, uint32_t track_mask, int pitch) {
    SeqPlayer *pl = find_player_by_handle(handle);
    int t;
    if (!pl) return;
    if (pitch < -32768) pitch = -32768;
    if (pitch > 32767)  pitch = 32767;
    for (t = 0; t < MAX_TRACKS; t++) {
        if (track_mask & (1u << t)) {
            pl->tracks[t].ext_pitch = (int16_t)pitch;
        }
    }
}

int audio_sdat_count_playing_seq(int seq_no) {
    int i, cnt = 0;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active && !g_players[i].is_seqarc && g_players[i].seq_no == seq_no) {
            cnt++;
        }
    }
    return cnt;
}

int audio_sdat_count_playing_player(int player_no) {
    int i, cnt = 0;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active && g_players[i].player_no == player_no) {
            cnt++;
        }
    }
    return cnt;
}

int audio_sdat_count_playing_seqarc(int arc_no, int idx) {
    int i, cnt = 0;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active && g_players[i].is_seqarc &&
            g_players[i].seq_no == arc_no && g_players[i].sub_idx == idx) {
            cnt++;
        }
    }
    return cnt;
}

int audio_sdat_handle_is_valid(uint32_t handle) {
    return find_player_by_handle(handle) != 0;
}

/* Called once per 60 Hz frame from NNS_SndMain() */
void audio_sdat_on_frame(void) {
    if (g_rendered_since_frame) {
        g_rendered_since_frame = 0;
        return;
    }
    /* Headless / video-only mode: step 192 / 60 = 3.2 sequencer ticks per video frame
     * without running the sample mixer so sequences/SFX progress and finish on time. */
    g_tick_accum += 192.0 / 60.0;
    while (g_tick_accum >= 1.0) {
        g_tick_accum -= 1.0;
        step_192hz_tick();
    }
}

/* ---- Stereo Float32 Mixer ---- */

static inline float soft_limit(float x) {
    if (!isfinite(x)) return 0.0f;
    if (x >  0.90f) return  0.90f + 0.10f * tanhf((x - 0.90f) * 5.0f);
    if (x < -0.90f) return -0.90f + 0.10f * tanhf((x + 0.90f) * 5.0f);
    return x;
}

void audio_sdat_render(float *out_interleaved, int num_frames) {
    const double sr = (double)g_sample_rate;
    const double ticks_per_sample = 192.0 / sr;
    int f = 0;

    if (!out_interleaved || num_frames <= 0) {
        return;
    }
    g_rendered_since_frame = 1;

    /* Render in small sub-blocks (~128 samples or until next 192 Hz tick) */
    while (f < num_frames) {
        int chunk = num_frames - f;
        int samples_to_tick = (int)ceil((1.0 - g_tick_accum) / ticks_per_sample);
        if (samples_to_tick < 1) samples_to_tick = 1;
        if (chunk > samples_to_tick) chunk = samples_to_tick;
        if (chunk > 128) chunk = 128;

        /* Zero output sub-block */
        memset(&out_interleaved[f * 2], 0, (size_t)chunk * 2u * sizeof(float));

        /* Mix all active voices */
        int vi;
        for (vi = 0; vi < MAX_VOICES; vi++) {
            Voice *v = &g_voices[vi];
            if (!v->active) continue;

            SeqPlayer *pl = (v->player_slot >= 0 && v->player_slot < MAX_SEQ_SLOTS) ? &g_players[v->player_slot] : 0;
            if (pl && pl->active && pl->paused) continue;

            SeqTrack *tr = (pl && v->track_idx >= 0 && v->track_idx < MAX_TRACKS) ? &pl->tracks[v->track_idx] : 0;

            float target_l = 0.0f;
            float target_r = 0.0f;
            float mod_val = 0.0f;

            if (!v->stopping) {
                /* Compute total attenuation in 0.1 dB (exact NitroSound SND_CalcDecibelSquare model) */
                float db = (float)snd_db_sq((int)v->vel)
                         + (float)(v->env_val >> 7);
                if (pl) {
                    db += (float)snd_db_sq((int)pl->seq_vol)
                        + (float)snd_db_sq((int)pl->master_vol)
                        + (float)snd_db_sq((int)(pl->ext_vol + 0.5f));
                }
                if (tr) {
                    db += (float)snd_db_sq((int)tr->vol)
                        + (float)snd_db_sq((int)tr->expr);
                }

                /* LFO modulation */
                if (tr && v->mod_delay_cnt == 0u && tr->mod_depth > 0u) {
                    float lfo = (float)snd_sin_lfo(v->mod_phase >> 5) / 127.0f;
                    mod_val = lfo * ((float)tr->mod_depth / 127.0f) * (float)tr->mod_range;
                }
                if (tr && tr->mod_type == 1u) {
                    db += mod_val * 60.0f;
                }

                /* Balanced DS master headroom (0.52f keeps full-chord BGM around ~0.4 peak, 0% limiter hit) */
                float gain = db_tenth_to_gain(db) * 0.52f;

                /* Pan: 0 = hard left, 64 = center, 127 = hard right */
                float pan_f = (float)((int)v->inst_pan + (tr ? ((int)tr->pan - 64) : 0));
                if (tr && tr->mod_type == 2u) {
                    pan_f += mod_val * 32.0f;
                }
                if (pan_f < 0.0f) pan_f = 0.0f;
                if (pan_f > 127.0f) pan_f = 127.0f;
                float pan_norm = pan_f / 127.0f;
                target_l = gain * cosf(pan_norm * 1.5707963f);
                target_r = gain * sinf(pan_norm * 1.5707963f);
            }

            float gl = v->cur_gain_l;
            float gr = v->cur_gain_r;
            float inv_chunk = 1.0f / (float)chunk;
            float dgl = (target_l - gl) * inv_chunk;
            float dgr = (target_r - gr) * inv_chunk;

            if (gl <= 0.00001f && gr <= 0.00001f && target_l <= 0.00001f && target_r <= 0.00001f) {
                v->cur_gain_l = 0.0f;
                v->cur_gain_r = 0.0f;
                if (v->stopping) {
                    v->active = 0;
                    continue;
                }
                if (v->type == 1u && v->swav && !v->swav->loop) {
                    double pitch_st = (double)((int)v->key - (int)v->orig_key);
                    double step = ((double)v->swav->sample_rate / sr) * pow(2.0, pitch_st / 12.0);
                    v->pos += step * (double)chunk;
                    if (v->pos >= (double)v->swav->num_samples) {
                        v->active = 0;
                    }
                }
                continue;
            }

            /* Pitch in semitones */
            double pitch_st = (double)v->porta_cur;
            if (tr) {
                pitch_st += ((double)tr->pitch_bend / 128.0) * (double)tr->bend_range;
                pitch_st += (double)tr->ext_pitch / 64.0;
                if (tr->mod_type == 0u) {
                    pitch_st += (double)mod_val;
                }
            }

            if (v->type == 1u && v->swav && v->swav->pcm) {
                const DecodedSwav *sw = v->swav;
                const int16_t *pcm = sw->pcm;
                double step = ((double)sw->sample_rate / sr) *
                              pow(2.0, ((double)((int)v->key - (int)v->orig_key) + pitch_st) / 12.0);
                double pos = v->pos;
                double loop_start = (double)sw->loop_start;
                double loop_end   = (double)sw->loop_end;
                double loop_len   = loop_end - loop_start;
                int n;

                for (n = 0; n < chunk; n++) {
                    if (pos >= loop_end) {
                        if (sw->loop && loop_len > 1.0) {
                            pos = loop_start + fmod(pos - loop_start, loop_len);
                        } else {
                            v->active = 0;
                            break;
                        }
                    }
                    uint32_t idx0 = (uint32_t)pos;
                    uint32_t idx1 = idx0 + 1u;
                    if (idx1 >= sw->loop_end) {
                        idx1 = sw->loop ? sw->loop_start : (sw->loop_end - 1u);
                    }
                    float frac = (float)(pos - (double)idx0);
                    float s0 = (float)pcm[idx0] * (1.0f / 32768.0f);
                    float s1 = (float)pcm[idx1] * (1.0f / 32768.0f);
                    float smp = s0 + (s1 - s0) * frac;

                    out_interleaved[(f + n) * 2 + 0] += smp * gl;
                    out_interleaved[(f + n) * 2 + 1] += smp * gr;
                    gl += dgl;
                    gr += dgr;
                    pos += step;
                }
                v->pos = pos;
            } else if (v->type == 2u) {
                /* PSG Pulse Wave */
                double freq = 440.0 * pow(2.0, ((double)((int)v->key - 69) + pitch_st) / 12.0);
                double step = freq / sr;
                double ph = v->psg_phase;
                double duty_thr = (double)kPsgDutyHigh[v->duty & 7u] / 8.0;
                int n;
                for (n = 0; n < chunk; n++) {
                    float smp = (ph < duty_thr) ? 0.45f : -0.45f;
                    out_interleaved[(f + n) * 2 + 0] += smp * gl;
                    out_interleaved[(f + n) * 2 + 1] += smp * gr;
                    gl += dgl;
                    gr += dgr;
                    ph += step;
                    if (ph >= 1.0) ph -= floor(ph);
                }
                v->psg_phase = ph;
            } else if (v->type == 3u) {
                /* PSG 15-bit LFSR Noise */
                double freq = 440.0 * pow(2.0, ((double)((int)v->key - 69) + pitch_st) / 12.0) * 8.0;
                double step = freq / sr;
                double ph = v->psg_phase;
                uint16_t lfsr = v->lfsr;
                int n;
                for (n = 0; n < chunk; n++) {
                    ph += step;
                    while (ph >= 1.0) {
                        ph -= 1.0;
                        uint16_t bit = lfsr & 1u;
                        lfsr >>= 1;
                        if (bit) lfsr ^= 0x6000u;
                        if (lfsr == 0u) lfsr = 0x7FFFu;
                    }
                    float smp = (lfsr & 1u) ? 0.35f : -0.35f;
                    out_interleaved[(f + n) * 2 + 0] += smp * gl;
                    out_interleaved[(f + n) * 2 + 1] += smp * gr;
                    gl += dgl;
                    gr += dgr;
                }
                v->psg_phase = ph;
                v->lfsr = lfsr;
            }

            v->cur_gain_l = target_l;
            v->cur_gain_r = target_r;
            if (v->stopping) {
                v->active = 0;
            }
        }

        /* Gentle DS DAC 1-pole low-pass (~15.5 kHz @ 48 kHz) + soft limiter */
        {
            const float lpf_a = 0.72f;
            float ll = g_lpf_l;
            float lr = g_lpf_r;
            int n;
            for (n = 0; n < chunk; n++) {
                float in_l = out_interleaved[(f + n) * 2 + 0];
                float in_r = out_interleaved[(f + n) * 2 + 1];
                ll += lpf_a * (in_l - ll);
                lr += lpf_a * (in_r - lr);
                out_interleaved[(f + n) * 2 + 0] = soft_limit(ll);
                out_interleaved[(f + n) * 2 + 1] = soft_limit(lr);
            }
            g_lpf_l = isfinite(ll) ? ll : 0.0f;
            g_lpf_r = isfinite(lr) ? lr : 0.0f;
        }

        f += chunk;
        g_tick_accum += (double)chunk * ticks_per_sample;
        while (g_tick_accum >= 1.0) {
            g_tick_accum -= 1.0;
            step_192hz_tick();
        }
    }
}

void audio_sdat_get_stats(AudioSdatStats *out) {
    int i;
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->loaded           = (g_sdat_buf != 0) ? 1 : 0;
    out->sdat_size        = g_sdat_size;
    out->seq_count        = g_seq_count;
    out->seqarc_count     = g_seqarc_count;
    out->seqarc_sub_count = g_seqarc_sub_total;
    out->bank_count       = g_bank_count;
    out->war_count        = g_war_count;
    out->swav_count       = g_swav_total;
    out->strm_count       = g_strm_count;
    for (i = 0; i < MAX_SEQ_SLOTS; i++) {
        if (g_players[i].active) out->active_players++;
    }
    for (i = 0; i < MAX_VOICES; i++) {
        if (g_voices[i].active) out->active_voices++;
    }
    out->total_ticks = g_total_192hz_ticks;
}
