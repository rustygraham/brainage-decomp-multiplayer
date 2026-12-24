typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern int Asri_MemSet(void *dst, int val, u32 size);

typedef struct Work020a0728 {
    u8 pad_0000[0x43c];
    s16 *out;
    u8 pad_0440[0x8];
    s32 count;
    u8 pad_044c[0x64ec];
    s8 state;
    u8 pad_6939[0xf];
    s16 arr1[5][12];
    s16 arr2[5][12];
    s16 arr3[5][12];
    u8 pad_6ab0[0x9000];
    s32 vec_ab0[12];
    u8 pad_fae0[0x8];
    s16 *p_ae8;
    s16 *p_aec;
    s16 *p_af0;
    s16 *p_af4;
    s16 *p_af8;
    s16 *p_afc;
    s32 *p_b00;
    u8 pad_fb04[0x9c];
    s32 vec_ba0[12];
    s32 flag_bd0;
} Work020a0728;

#define CALC_SHIFT(j) \
    ((((j) >= 0 && (j) <= 0) ? 4 : 0) + \
     (((j) >= 1 && (j) <= 2) ? 7 : 0) + \
     (((j) >= 3 && (j) <= 11) ? 8 : 0) + \
     (((j) >= 12 && (j) <= 12) ? 5 : 0) + \
     (((j) >= 13 && (j) <= 14) ? 8 : 0) + \
     (((j) >= 15 && (j) <= 23) ? 9 : 0) + \
     (((j) >= 24 && (j) <= 24) ? 6 : 0) + \
     (((j) >= 25 && (j) <= 26) ? 9 : 0) + \
     (((j) >= 27 && (j) <= 35) ? 10 : 0) + 3)

void Asri_AdaptCodebookNoise(Work020a0728 *ctx) {
    s32 diff[12];
    s16 temp[12];
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    s32 sum;
    s32 shift;
    s32 count = ctx->count;
    s16 *out = ctx->out;
    s16 *p_ae8 = ctx->p_ae8;
    s16 *p_aec = ctx->p_aec;
    s16 *p_af0 = ctx->p_af0;
    s16 *p_af4 = ctx->p_af4;
    s16 *p_af8 = ctx->p_af8;
    s16 *p_afc = ctx->p_afc;

    if (ctx->state == 1) {
        if (ctx->flag_bd0 > 0x8000) {
            for (i = 0; i < 12; i++) {
                diff[i] = ctx->vec_ab0[i] - ctx->p_b00[i] - ((ctx->vec_ba0[i] * 6) >> 3);
            }
        } else {
            for (i = 0; i < 12; i++) {
                diff[i] = ctx->vec_ab0[i] - ctx->p_b00[i];
            }
        }

        for (i = 0; i < 5; i++) {
            for (j = 0; j < 12; j++) {
                sum = 0;
                for (k = 0; k < 12; k++, p_ae8++) {
                    sum += (*p_ae8) * diff[k];
                }
                shift = CALC_SHIFT(j);
                if (shift > 28) {
                    ctx->arr1[i][j] = (s16)(sum << (shift - 28));
                } else {
                    ctx->arr1[i][j] = (s16)(sum >> (28 - shift));
                }
            }
        }

        for (i = 0; i < 5; i++) {
            for (j = 0; j < 12; j++) {
                sum = 0;
                for (k = 0; k < 12; k++, p_af0++) {
                    sum += (*p_af0) * diff[k];
                }
                shift = CALC_SHIFT(j);
                if (shift > 28) {
                    ctx->arr2[i][j] = (s16)(sum << (shift - 28));
                } else {
                    ctx->arr2[i][j] = (s16)(sum >> (28 - shift));
                }
            }
        }

        for (i = 0; i < 5; i++) {
            for (j = 0; j < 12; j++) {
                sum = 0;
                for (k = 0; k < 12; k++, p_af8++) {
                    sum += (*p_af8) * diff[k];
                }
                shift = CALC_SHIFT(j);
                if (shift > 28) {
                    ctx->arr3[i][j] = (s16)(sum << (shift - 28));
                } else {
                    ctx->arr3[i][j] = (s16)(sum >> (28 - shift));
                }
            }
        }

        for (i = 0; i < count; i++) {
            Asri_MemSet(temp, 0, sizeof(temp));
            for (m = 0; m < 5; m++, p_aec++) {
                for (k = 0; k < 12; k++) {
                    temp[k] += ((*p_aec) * ctx->arr1[m][k]) >> 11;
                }
            }
            for (j = 0; j < 12; j++) {
                out[j] += temp[j];
            }
            out += 36;
        }
        ctx->state = 2;
    } else if (ctx->state == 2) {
        for (i = 0; i < count; i++) {
            Asri_MemSet(temp, 0, sizeof(temp));
            for (k = 0; k < 5; k++, p_af4++) {
                for (j = 0; j < 12; j++) {
                    temp[j] += ((*p_af4) * ctx->arr2[k][j]) >> 11;
                }
            }
            for (j = 12; j < 24; j++) {
                out[j] += temp[j - 12];
            }
            out += 36;
        }
        ctx->state = 3;
    } else if (ctx->state == 3) {
        for (i = 0; i < count; i++) {
            Asri_MemSet(temp, 0, sizeof(temp));
            for (k = 0; k < 5; k++, p_afc++) {
                for (j = 0; j < 12; j++) {
                    temp[j] += ((*p_afc) * ctx->arr3[k][j]) >> 11;
                }
            }
            for (j = 24; j < 36; j++) {
                out[j] += temp[j - 24];
            }
            out += 36;
        }
        ctx->state = -2;
    }
}
