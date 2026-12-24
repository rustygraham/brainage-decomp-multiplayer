typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad00[8];
    u8 buf[0x80];
    u32 totalBits;
    u32 bytePos;
    u8 pad90[8];
    u8 bitMask;
} HuffEncCtx;

typedef struct {
    u8 pad00[2];
    u8 bitLen;
    u8 bytes[1];
} HuffCode;

void Asri_HuffEncodeWriteBits(HuffEncCtx *ctx, const HuffCode *code) {
    s32 i;
    u8 mask = 1;
    s32 byteIdx = 0;

    for (i = 0; i < code->bitLen; i++) {
        if ((mask & code->bytes[byteIdx]) != 0) {
            ctx->buf[ctx->bytePos] |= ctx->bitMask;
        } else {
            ctx->buf[ctx->bytePos] &= ~ctx->bitMask;
        }

        ctx->bitMask <<= 1;
        if (ctx->bitMask == 0) {
            ctx->bitMask = 1;
            ctx->bytePos++;
        }

        mask <<= 1;
        if (mask == 0) {
            mask = 1;
            byteIdx++;
        }
    }

    ctx->totalBits += code->bitLen;
}
