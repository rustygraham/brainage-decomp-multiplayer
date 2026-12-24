typedef int s32;
typedef short s16;

extern s16 data_020e557c;
extern s16 data_020e5580;
extern s16 data_020e5568;

extern s32 data_020e57e0[16];
extern s32 data_020e5760[16];
extern s32 data_020e58e0[16];
extern s32 data_020e5c60[32];
extern s32 data_020e5be0[32];
extern s32 data_020e5b60[32];
extern s32 data_020e5ae0[32];
extern s32 data_020e5a60[32];
extern s32 data_020e59e0[32];
extern s32 data_020e5ce0[64];
extern s32 data_020e5fe0[64];
extern s32 data_020e5ee0[64];
extern s32 data_020e5de0[64];

#define SUM_ABS_RING(out_var, buf, idx, win, ring_size, scale) \
    do { \
        sum = 0; \
        p = &(buf)[idx]; \
        n1 = ((idx) < ((win) - 1)) ? ((idx) + 1) : (win); \
        k = n1; \
        while (k-- != 0) { \
            if (*p < 0) { \
                sum -= *p; \
            } else { \
                sum += *p; \
            } \
            p--; \
        } \
        p = &(buf)[(ring_size) - 1]; \
        k = (win) - n1; \
        while (k-- != 0) { \
            if (*p < 0) { \
                sum -= *p; \
            } else { \
                sum += *p; \
            } \
            p--; \
        } \
        (out_var) = (sum * (scale)) >> 7; \
    } while (0)

void Asri_FilterbankExtractEnergies(s32 *out) {
    s32 sum;
    s32 idx0, idx1, idx2;
    s32 n1;
    const s32 *p;
    s32 k;

    idx0 = (data_020e557c + 0x10) & 0xf;
    SUM_ABS_RING(out[0], data_020e57e0, idx0, 6, 16, 0x15);
    SUM_ABS_RING(out[1], data_020e5760, idx0, 6, 16, 0x15);
    SUM_ABS_RING(out[2], data_020e58e0, idx0, 6, 16, 0x15);

    idx1 = (data_020e5580 + 0x19) & 0x1f;
    SUM_ABS_RING(out[3], data_020e5c60, idx1, 12, 32, 0xa);
    SUM_ABS_RING(out[4], data_020e5be0, idx1, 12, 32, 0xa);
    SUM_ABS_RING(out[5], data_020e5b60, idx1, 12, 32, 0xa);
    SUM_ABS_RING(out[6], data_020e5ae0, idx1, 12, 32, 0xa);
    SUM_ABS_RING(out[7], data_020e5a60, idx1, 12, 32, 0xa);
    SUM_ABS_RING(out[8], data_020e59e0, idx1, 12, 32, 0xa);

    idx2 = (data_020e5568 + 0x2b) & 0x3f;
    SUM_ABS_RING(out[9], data_020e5ce0, idx2, 24, 64, 5);
    SUM_ABS_RING(out[10], data_020e5fe0, idx2, 24, 64, 5);
    SUM_ABS_RING(out[11], data_020e5ee0, idx2, 24, 64, 5);
    SUM_ABS_RING(out[12], data_020e5de0, idx2, 24, 64, 5);
}
