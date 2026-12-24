typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;

typedef struct VoiceSub {
    s32 count;
    s32 maxEnd;
} VoiceSub;

typedef struct VoiceCtx {
    u8 pad0[0x24];
    const s16 *mean;
    const u16 *weight;
    VoiceSub sub;
    u8 pad34[0x2abc - 0x34];
    s32 out[1];
} VoiceCtx;

void Asri_ComputeCodebookDistances(VoiceCtx *ctx, const s16 *src, s32 start, s32 end) {
    VoiceSub *sub = &ctx->sub;
    s32 count = sub->count;
    const u16 *pWeight = ctx->weight + start * 36;
    const s16 *pMean = ctx->mean + start * 36;
    s32 *pOut = &ctx->out[start * count];
    s32 i;

    if (end >= sub->maxEnd) {
        end = sub->maxEnd;
    }

    for (i = start; i < end; i++) {
        const s16 *pSrc = src;
        s32 j;
        for (j = 0; j < count; j++) {
            s32 sum = 0;
            s32 d;

            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;
            d = *pSrc++ - *pMean++; d = (d * *pWeight++) >> 9; sum += d * d;

            *pOut++ = sum >> 12;
        }
    }
}
