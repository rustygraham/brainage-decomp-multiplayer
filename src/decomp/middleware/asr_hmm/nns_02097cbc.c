typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u16 *pTree;     /* 0x00 */
    u32 pad04;      /* 0x04 */
    const u8 *buf;  /* 0x08 */
    u32 maxBits;    /* 0x0c */
    u8 bitMask;     /* 0x10 */
    u8 pad11[3];
    u32 bitPos;     /* 0x14 */
    u32 byteIdx;    /* 0x18 */
} HuffCtx;

u32 Asri_HuffDecodeSymbol(HuffCtx *ctx, u16 *pOut) {
    u32 hr = 0x80004005;
    u16 *pNode = ctx->pTree;
    u32 bitCount = 0;

    while (hr != 0 && ctx->bitPos <= ctx->maxBits) {
        u16 val = *pNode;
        if ((val & 0x3f00) != 0) {
            if ((val & 0xff00) == 0xff00) {
                *pOut = (u16)(val ^ 0xffff);
            } else {
                *pOut = val;
            }
            hr = 0;
        } else {
            if (ctx->bitMask & ctx->buf[ctx->byteIdx]) {
                pNode += (val & 0xff) + ((val >> 6) & 0x300);
            }
            bitCount++;
            pNode++;
            ctx->bitPos++;
            ctx->bitMask <<= 1;
            if (ctx->bitMask == 0) {
                ctx->bitMask = 1;
                ctx->byteIdx++;
            }
        }
    }

    if (hr != 0) {
        bitCount = 0;
    }

    return bitCount;
}
