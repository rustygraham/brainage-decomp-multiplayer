typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct Chunk0209deb0 {
    s32 type;
    u8 *data;
    s32 size;
} Chunk0209deb0;

typedef struct Entry13e84 {
    u8 *ptr;
    s32 len;
} Entry13e84;

typedef struct Entry160a8 {
    u8 *ptr;
    s16 f4;
    s16 f6;
} Entry160a8;

typedef struct Entry16b98 {
    s16 f0;
    u16 pad;
    u8 *f4;
    s32 f8;
} Entry16b98;

typedef struct Work0209deb0 {
    u8 pad_0000[0x418];
    s32 f0418;
    s32 f041c;
    s32 f0420;
    s32 f0424;
    s32 f0428;
    s32 f042c;
    s32 *f0430;
    s16 *f0434;
    s16 *f0438;
    s16 *f043c;
    s16 *f0440;
    s32 f0444;
    s32 f0448;
    u8 *f044c;
    u8 pad_0450[0x4288];
    s32 f46d8;
    s32 f46dc;
    u8 *f46e0;
    s8 **f46e4;
    u8 *f46e8;
    s8 *arr_46ec[100];
    void **f487c;
    u8 *f4880;
    u8 *f4884;
    s32 f4888;
    s32 f488c;
    s32 f4890;
    s32 f4894;
    s32 f4898;
    s32 f489c;
    u8 pad_48a0[0x944];
    s32 f51e4;
    u8 pad_51e8[0x1751];
    u8 f6939;
    u8 pad_693a[0x91ae];
    s16 *p_ae8;
    s16 *p_aec;
    s16 *p_af0;
    s16 *p_af4;
    s16 *p_af8;
    s16 *p_afc;
    s32 *p_b00;
    u8 pad_fb04[0x38];
    u8 buf_fb3c[0x60];
    u8 pad_fb9c[0x38];
    s32 f_fbd4;
    u8 *f_fbd8;
    u8 buf_fbdc[0x41a0];
    void *arr_13d7c[65];
    void *f13e80;
    Entry13e84 arr_13e84[100];
    u8 buf_141a4[0x15e0];
    void *f15784;
    s32 f15788;
    s32 f1578c;
    s32 f15790;
    void *f15794;
    u32 pad_15798;
    s32 f1579c;
    u8 buf_157a0[0x9c];
    u8 buf_1583c[0x86c];
    Entry160a8 arr_160a8[65];
    s32 f162b0;
    u8 *f162b4;
    void *f162b8;
    u8 *f162bc;
    s32 f162c0;
    u8 *f162c4;
    s32 f162c8;
    s32 f162cc;
    s32 f162d0;
    u8 *f162d4;
    s32 f162d8;
    u8 *f162dc;
    Entry16b98 *f162e0;
    s16 **f162e4;
    s32 f162e8;
    s32 f162ec;
    s16 f162f0;
    u16 pad_162f2;
    s32 f162f4;
    u8 **f162f8;
    s8 f162fc;
    u8 pad_162fd[3];
    s32 f16300;
    u16 f16304;
    u16 pad_16306;
    s16 *f16308;
    u8 pad_1630c[0x88c];
    Entry16b98 arr_16b98[45];
    s16 *arr_16db4[300];
    u8 *arr_17264[10];
} Work0209deb0;

extern int Asri_MemSet(void *dst, int val, u32 size);
extern int Asri_MemCpy(void *dst, const void *src, u32 size);
extern void Asri_AcousticModelPostLoadStub(void *sub);
extern void *Asri_TriphoneDeserializeTree(Work0209deb0 *ctx);
extern void Asri_TriphoneAssignLeafIds(Work0209deb0 *ctx, void *node);
extern s32 Asri_G2pInitCodec(void *a0, void *a1, s32 a2, void *a3, void *a4, s32 a5, s32 a6, void *a7, s32 a8);
extern void Asri_UpdateChannelMean(Work0209deb0 *ctx);

s32 Asri_LoadModelChunks(Work0209deb0 *ctx, s32 arg1, Chunk0209deb0 *chunks, s32 count) {
    s32 i;

    ctx->f51e4 = arg1;
    Asri_MemSet(&ctx->f0418, 0, 0x42bc);
    Asri_MemSet(&ctx->f46d8, 0, 0x14);
    Asri_MemSet(&ctx->f487c, 0, 0x24);
    Asri_MemSet(&ctx->f15794, 0, 0xb20);

    for (i = 0; i < count; i++) {
        s32 *hdr = (s32 *)chunks[i].data;
        u8 *p = chunks[i].data;
        switch (chunks[i].type) {
        case 1: {
            if ((u32)chunks[i].size < 11 * sizeof(s32)) {
                return -1;
            }
            if (hdr[0] != arg1) {
                return -1;
            }
            ctx->f0444 = hdr[1];
            if (ctx->f0444 > 3) {
                return -1;
            }
            ctx->f0448 = hdr[2];
            if (ctx->f0444 * ctx->f0448 > 0x600) {
                return -1;
            }
            ctx->f041c = hdr[3];
            if (hdr[4] != ctx->f041c) {
                return -1;
            }
            if (ctx->f041c > 0x7d0) {
                return -1;
            }
            ctx->f0428 = hdr[5];
            ctx->f042c = hdr[6];
            if (ctx->f0428 != ctx->f042c) {
                return -1;
            }
            ctx->f0420 = hdr[7];
            ctx->f0418 = hdr[8];
            if (ctx->f0418 > 0x2bc) {
                return -1;
            }
            ctx->f0424 = hdr[9];
            p += 40;
            if (chunks[i].size != 0x2a
                + ctx->f0418 * 4
                + ctx->f0428 * 2
                + ctx->f042c * 2
                + ctx->f0420 * 2
                + ctx->f0424 * 2
                + (ctx->f0448 <= 0x100 ? 1 : 2) * (ctx->f0444 * ctx->f041c)) {
                return -1;
            }
            ctx->f0430 = (s32 *)p;
            p += ctx->f0418 * 4;
            ctx->f043c = (s16 *)p;
            p += ctx->f0428 * 2;
            ctx->f0440 = (s16 *)p;
            p += ctx->f042c * 2;
            ctx->f0434 = (s16 *)p;
            p += ctx->f0420 * 2;
            ctx->f0438 = (s16 *)p;
            p += ctx->f0424 * 2;
            if (*(s16 *)p == 0) {
                return -1;
            }
            p += 2;
            ctx->f044c = p;
            Asri_AcousticModelPostLoadStub(&ctx->f0418);
            break;
        }
        case 2: {
            s32 offset;
            s32 strLen;
            s8 *end;
            s32 j;
            if ((u32)chunks[i].size < 3 * sizeof(s32)) {
                return -1;
            }
            if (hdr[0] != arg1) {
                return -1;
            }
            ctx->f46d8 = hdr[1];
            ctx->f46dc = hdr[2];
            offset = 12 + ctx->f46d8 * 8 + ctx->f46dc * 12;
            if (chunks[i].size < offset) {
                return -1;
            }
            p += 12;
            ctx->f46e0 = p;
            p += ctx->f46d8 * 8;
            ctx->f46e8 = p;
            if (chunks[i].size <= offset) {
                break;
            }
            offset += sizeof(s32);
            if ((u32)chunks[i].size < (u32)offset) {
                return -1;
            }
            p += ctx->f46dc * 12;
            strLen = *(s32 *)p;
            if (chunks[i].size != offset + strLen) {
                return -1;
            }
            ctx->f46e4 = ctx->arr_46ec;
            p += 4;
            end = (s8 *)p + strLen;
            for (j = 0; j < ctx->f46d8; j++, p++) {
                ctx->arr_46ec[j] = (s8 *)p;
                while (*(s8 *)p != 0 && (s8 *)p < end) {
                    p++;
                }
                if ((s8 *)p == end) {
                    return -1;
                }
            }
            break;
        }
        case 5: {
            if (chunks[i].size != 4 + ((720 + ctx->f0448 * 5) * 3) * sizeof(s16) + 12 * 4) {
                return -1;
            }
            if (hdr[0] != arg1) {
                return -1;
            }
            ctx->p_ae8 = (s16 *)(hdr + 1);
            p += 4 + 0x5a0;
            ctx->p_aec = (s16 *)p;
            p += ctx->f0448 * 10;
            ctx->p_af0 = (s16 *)p;
            p += 0x5a0;
            ctx->p_af4 = (s16 *)p;
            p += ctx->f0448 * 10;
            ctx->p_af8 = (s16 *)p;
            p += 0x5a0;
            ctx->p_afc = (s16 *)p;
            p += ctx->f0448 * 10;
            ctx->p_b00 = (s32 *)p;
            break;
        }
        case 3: {
            s32 j;
            s32 n1, n2, n3, n4;
            if (chunks[i].size <= 0) {
                break;
            }
            ctx->f1578c = chunks[i].size;
            ctx->f15790 = 0x2c;
            if (ctx->f1578c < ctx->f15790) {
                return -1;
            }
            if (hdr[0] != arg1) {
                return -1;
            }
            ctx->f4888 = hdr[1];
            ctx->f488c = hdr[2];
            ctx->f4890 = hdr[3];
            ctx->f4894 = hdr[4];
            ctx->f4898 = hdr[5];
            ctx->f489c = hdr[6];
            n1 = hdr[7];
            n2 = hdr[8];
            n3 = hdr[9];
            n4 = hdr[10];
            ctx->f15790 += n1 * 4 + n2;
            if (ctx->f1578c < ctx->f15790) {
                return -1;
            }
            p += 44;
            ctx->f4884 = p;
            p += n1 * 4;
            ctx->f4880 = p;
            p += n2;
            if (n4 > 100 || n3 > 65) {
                return -1;
            }
            for (j = 0; j < n4; j++) {
                ctx->f15790 += 1;
                if (ctx->f1578c < ctx->f15790) {
                    return -1;
                }
                ctx->arr_13e84[j].len = *p++;
                ctx->f15790 += ctx->arr_13e84[j].len;
                if (ctx->f1578c < ctx->f15790) {
                    return -1;
                }
                ctx->arr_13e84[j].ptr = p;
                p += ctx->arr_13e84[j].len;
            }
            ctx->f13e80 = ctx->buf_fbdc;
            ctx->f15784 = ctx->buf_141a4;
            ctx->f15788 = 0;
            Asri_MemSet(ctx->buf_fbdc, 0, 0x41a0);
            Asri_MemSet(ctx->buf_141a4, 0, 0x15e0);
            ctx->f_fbd8 = p;
            j = n3;
            while (j--) {
                if (j == ctx->f488c) {
                    ctx->arr_13d7c[j] = 0;
                } else {
                    ctx->arr_13d7c[j] = Asri_TriphoneDeserializeTree(ctx);
                    if (ctx->arr_13d7c[j] == 0) {
                        return -1;
                    }
                    Asri_TriphoneAssignLeafIds(ctx, ctx->arr_13d7c[j]);
                }
            }
            if (ctx->f1578c != ctx->f15790) {
                return -1;
            }
            ctx->f487c = ctx->arr_13d7c;
            break;
        }
        case 4: {
            s32 offset;
            s32 n;
            s32 len_b4;
            s32 j;
            if (chunks[i].size <= 0) {
                break;
            }
            offset = 0x34;
            if (chunks[i].size < offset) {
                return -1;
            }
            if (hdr[0] != arg1) {
                return -1;
            }
            ctx->f162b8 = &ctx->f162e0;
            ctx->f162e0 = ctx->arr_16b98;
            ctx->f162e4 = ctx->arr_16db4;
            ctx->f162f8 = ctx->arr_17264;
            ctx->f162c0 = hdr[1];
            ctx->f162c8 = hdr[2];
            ctx->f162cc = hdr[3];
            ctx->f162d0 = hdr[4];
            ctx->f162d8 = hdr[5];
            ctx->f162e8 = hdr[6];
            ctx->f162ec = hdr[7];
            ctx->f162f0 = (s16)hdr[8];
            ctx->f162fc = (s8)hdr[9];
            ctx->f16300 = hdr[10];
            ctx->f16304 = (u16)hdr[11];
            ctx->f162f4 = hdr[12];
            p += 52;
            if (ctx->f162fc > 45) {
                return -1;
            }
            if (ctx->f162f4 > 10) {
                return -1;
            }
            offset += ctx->f162d0 * 4;
            if (chunks[i].size < offset) {
                return -1;
            }
            ctx->f162d4 = p;
            p += ctx->f162d0 * 4;
            for (j = 0; j < ctx->f162fc; j++) {
                offset += 8;
                if (chunks[i].size < offset) {
                    return -1;
                }
                ctx->arr_16b98[j].f0 = (s16)((s32 *)p)[0];
                ctx->arr_16b98[j].f8 = ((s32 *)p)[1];
                p += 8;
                offset += ctx->arr_16b98[j].f8;
                if (chunks[i].size < offset) {
                    return -1;
                }
                ctx->arr_16b98[j].f4 = p;
                p += ctx->arr_16b98[j].f8;
            }
            offset += 2;
            if (chunks[i].size < offset) {
                return -1;
            }
            n = *(s16 *)p;
            if (n > 300) {
                return -1;
            }
            p += 2;
            for (j = 0; j < n; j++) {
                s32 len;
                offset += 2;
                if (chunks[i].size < offset) {
                    return -1;
                }
                len = *(s16 *)p;
                p += 2;
                offset += len * 2;
                if (chunks[i].size < offset) {
                    return -1;
                }
                ctx->arr_16db4[j] = (s16 *)p;
                p += len * 2;
            }
            ctx->arr_16db4[j] = 0;
            offset += (ctx->f16304 + 1) * 2;
            if (chunks[i].size < offset) {
                return -1;
            }
            ctx->f16308 = (s16 *)p;
            p += (ctx->f16304 + 1) * 2;
            for (j = 0; j < ctx->f162f4; j++) {
                s32 len;
                offset += 1;
                if (chunks[i].size < offset) {
                    return -1;
                }
                len = *p++;
                offset += len;
                if (chunks[i].size < offset) {
                    return -1;
                }
                ctx->arr_17264[j] = p;
                p += len;
            }
            offset += ctx->f162c0 + ctx->f162c8 + ctx->f162d8 + 1;
            if (chunks[i].size < offset) {
                return -1;
            }
            ctx->f162bc = p;
            p += ctx->f162c0;
            ctx->f162c4 = p;
            p += ctx->f162c8;
            ctx->f162dc = p;
            p += ctx->f162d8;
            len_b4 = *p++;
            offset += len_b4;
            if (chunks[i].size < offset) {
                return -1;
            }
            ctx->f162b4 = p;
            Asri_MemSet(&ctx->f15794, 0, 0xb20);
            if (chunks[i].size > offset) {
                p += len_b4;
                ctx->f162b0 = *p++;
                offset += 1;
                if (ctx->f162b0 > 65) {
                    return -1;
                }
                for (j = 0; j < ctx->f162b0; j++) {
                    s32 len;
                    offset += 1;
                    if (chunks[i].size < offset) {
                        return -1;
                    }
                    len = *p++;
                    ctx->arr_160a8[j].f4 = (s16)(len - 1);
                    offset += len + 1;
                    if (chunks[i].size < offset) {
                        return -1;
                    }
                    ctx->arr_160a8[j].ptr = p;
                    p += len;
                    ctx->arr_160a8[j].f6 = (s16)(*p++);
                }
                if (offset != chunks[i].size) {
                    return -1;
                }
            }
            ctx->f1579c = 1;
            if (Asri_G2pInitCodec(ctx->buf_157a0, ctx->f162bc, ctx->f162c0, ctx->buf_1583c, ctx->f162c4, ctx->f162c8, ctx->f162cc, ctx->f162dc, ctx->f162d8) == 0) {
                return -1;
            }
            ctx->f15794 = &ctx->f162b4;
            break;
        }
        case 6: {
            if (chunks[i].size <= 0) {
                break;
            }
            if (chunks[i].size != 0x60) {
                return -1;
            }
            Asri_MemCpy(ctx->buf_fb3c, hdr, 0x60);
            ctx->f_fbd4 = 0x2bc;
            Asri_UpdateChannelMean(ctx);
            break;
        }
        }
    }

    if (ctx->f0438 == 0 ||
        ctx->f46e8 == 0 ||
        (ctx->f487c == 0 && ctx->f46e4 == 0) ||
        (ctx->f15794 == 0 && ctx->f51e4 != 1)) {
        return -1;
    }

    ctx->f6939 = 0;
    return 0;
}
