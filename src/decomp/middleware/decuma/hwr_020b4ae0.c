typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;

typedef struct {
    u8 pad00[0x0c];
    u32 off0c;
    u8 pad10[0x14];
    u32 off24;
    u8 pad28[0x13];
    u8 unk3b;
} HwrHeader020b4ae0;

typedef struct {
    u8 pad00[0x05];
    u8 unk05;
} HwrSubA020b4ae0;

typedef struct {
    u8 unk00;
} HwrSubB020b4ae0;

typedef struct {
    u32 pad00;
    HwrHeader020b4ae0 *hdr;
    u8 pad08[0x08];
    u8 unk10;
} HwrCtx020b4ae0;

extern HwrSubA020b4ae0 *DecumaWord_IterGetSymbolEntry(HwrCtx020b4ae0 *ctx);
extern HwrSubB020b4ae0 *DecumaWord_IterGetSubNode(HwrCtx020b4ae0 *ctx);

#pragma opt_propagation off

void *DecumaWord_IterGetDiacriticStrOffset(HwrCtx020b4ae0 *ctx) {
    HwrSubA020b4ae0 *a;
    HwrSubB020b4ae0 *b;
    HwrHeader020b4ae0 *hdr;
    s8 *table;
    u8 b0;

    if (ctx->unk10 != 0) {
        a = DecumaWord_IterGetSymbolEntry(ctx);
        b = DecumaWord_IterGetSubNode(ctx);
        b0 = b->unk00;
        hdr = ctx->hdr;
        table = (s8 *)hdr + hdr->off24;
        return (u32 *)((u8 *)hdr + hdr->off0c) + table[a->unk05 * hdr->unk3b + b0];
    }

    return 0;
}
