typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct {
    u8 pad0[0x54];
    u8 energyState[0x5180];
    s32 f51d4;
    u8 pad51d8[0x10];
    s32 f51e8;
    u8 pad51ec[0x10];
    s32 f51fc[13];
    u8 energyResult[8];
    s32 f5238;
    s16 featBuf[29][36]; /* 0x523c, stride 0x48 (36 * 2) */
    u8 pad5a64[0x4fc];
    s32 f5f60[1];
    u8 pad5f64[0x9c4];
    s32 f6928;
    s32 f692c;
    u8 pad6930[8];
    s8 f6938;
    s8 pad6939;
    s8 f693a;
    s8 pad693b;
    u8 pad693c[4];
    s32 f6940;
    u8 pad6944[0x916c];
    s32 fab0[12];
    s32 fae0;
    s32 fae4;
    u8 padae8[0x1c];
    s32 fb04[13];
    s32 fb38;
    u8 padfb3c[0x94];
    s32 fbd0;
} VoiceCtx;

extern void Asri_ApplyPreEmphasis(VoiceCtx *context, int count);
extern void Asri_FilterbankProcess128(const s32 *samples, s32 *result);
extern void Asri_VadUpdate(void *input, void *result, void *state);
extern s32 _s32_div_f(s32 num, s32 den);
extern void Asri_AdaptCodebookNoise(VoiceCtx *context);
extern void Asri_ComputeCepstra(VoiceCtx *transform, void *samples, s16 *output);
extern void Asri_ComputeDeltaCepstra(VoiceCtx *context, int index, int column);
extern int Asri_EngineDecodeFrameStep(const s16 *samples, VoiceCtx *context);
extern void Asri_ApplyChannelMeanShift(VoiceCtx *context);
extern void Asri_EngineDecodeFrameFull(const s16 *samples, VoiceCtx *context);
extern const s32 data_020c8320[];

s32 Asri_EngineProcessFrame(VoiceCtx *ctx, void **outEnergy) {
    s32 flag = 0;
    s32 i;

    Asri_ApplyPreEmphasis(ctx, 0x80);
    Asri_FilterbankProcess128(ctx->f5f60, ctx->f51fc);
    Asri_VadUpdate(&ctx->f51e8, ctx->energyResult, ctx->energyState);
    *outEnergy = ctx->energyResult;

    if (ctx->f693a == 0) {
        ctx->f5238 = 2;
    }

    if (ctx->fb38 < 5) {
        i = ctx->f51e8;
        while (i--) {
            ctx->fb04[i] += ctx->f51fc[i];
        }
        ctx->fb38++;
        if (ctx->fb38 == 5) {
            ctx->fbd0 = 0;
            i = ctx->f51e8;
            while (i--) {
                ctx->fb04[i] /= 5;
                ctx->fbd0 += ctx->fb04[i];
                if (data_020c8320[i] > ctx->fb04[i]) {
                    ctx->fb04[i] = data_020c8320[i] - ctx->fb04[i];
                } else {
                    ctx->fb04[i] = 0;
                }
            }
        }
    } else {
        i = ctx->f51e8;
        while (i--) {
            ctx->f51fc[i] += ctx->fb04[i];
        }
    }

    switch (ctx->f5238) {
    case 3:
        return -4;
    case 2:
        if (ctx->f6938 == 0) {
            ctx->f6938 = 1;
            if (ctx->fae4 == 0) {
                for (i = 0; i < 12; i++) {
                    s32 shift =
                        ((i >= 0 && i <= 0) ? 4 : 0) +
                        ((i >= 1 && i <= 2) ? 7 : 0) +
                        ((i >= 3 && i <= 11) ? 8 : 0) +
                        ((i >= 12 && i <= 12) ? 5 : 0) +
                        ((i >= 13 && i <= 14) ? 8 : 0) +
                        ((i >= 15 && i <= 23) ? 9 : 0) +
                        ((i >= 24 && i <= 24) ? 6 : 0) +
                        ((i >= 25 && i <= 26) ? 9 : 0) +
                        ((i >= 27 && i <= 35) ? 10 : 0);
                    ctx->fab0[i] = _s32_div_f(ctx->fab0[i] << (8 - shift), ctx->fae0);
                }
                Asri_AdaptCodebookNoise(ctx);
                ctx->fae4 = 1;
            }
            if (ctx->f693a != 0 && ctx->f692c > 0) {
                s32 back = ctx->f692c;
                if (back >= 15) {
                    back = 15;
                }
                ctx->f6940 = (ctx->f6928 - back + 19) % 29;
            }
            flag = 1;
        }
        break;
    case 1:
        break;
    }

    Asri_ComputeCepstra(ctx, &ctx->f51e8, ctx->featBuf[ctx->f6928]);

    if (ctx->f5238 == 1 && ctx->f6938 == 0) {
        s32 idx = (ctx->f6928 + 19) % 29;
        s32 j;
        for (j = 0; j < 12; j++) {
            ctx->fab0[j] += ctx->featBuf[idx][j];
        }
        ctx->fae0++;
    }

    Asri_ComputeDeltaCepstra(ctx, ctx->f6928, 0);
    Asri_ComputeDeltaCepstra(ctx, (ctx->f6928 + 27) % 29, 12);

    if (ctx->f692c < 0) {
        ctx->f692c++;
    } else {
        ctx->f692c++;
        if (ctx->f6938 != 0) {
            if (ctx->f6940 != 30) {
                if (ctx->f6938 == -2) {
                    s32 steps;
                    s32 target = (ctx->f6928 + 19) % 29;
                    steps = (ctx->f51d4 > -1) ? 3 : 2;
                    while (steps--) {
                        if (Asri_EngineDecodeFrameStep(ctx->featBuf[ctx->f6940], ctx) == -2) {
                            if (ctx->f6940 == target) {
                                ctx->f6940 = 30;
                                break;
                            }
                            ctx->f6940 = (ctx->f6940 + 1) % 29;
                        }
                    }
                } else {
                    if (flag == 0) {
                        Asri_AdaptCodebookNoise(ctx);
                    }
                    if (ctx->f6938 == -2) {
                        Asri_ApplyChannelMeanShift(ctx);
                    }
                }
            } else {
                Asri_EngineDecodeFrameFull(ctx->featBuf[(ctx->f6928 + 19) % 29], ctx);
            }
        }
    }

    ctx->f6928 = (ctx->f6928 + 1) % 29;
    return 0;
}
