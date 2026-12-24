typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct DictNode {
    s32 header;
    s32 entries[1];
} DictNode;

typedef struct CandItem {
    s32 score;
    DictNode *node;
    u16 sub_idx;
    u16 prev_idx;
} CandItem;

typedef struct PathHeader {
    s32 score;
    s16 bonus;
    u8 len;
    u8 step;
    u16 chars[1];
} PathHeader;

typedef struct Ctx {
    u32 field_00;
    void **table_04;
    s32 field_08;
    u8 pad_0c[0x20];
    u8 buf0[0x428];
    u8 buf1[0x428];
    CandItem items[5];
} Ctx;

extern s32 Asri_G2pStrLen(void *arg1);
extern void *Asri_MemSet(void *dst, s32 val, u32 size);
extern void *Asri_MemCpy(void *dst, const void *src, u32 size);
extern void Asri_G2pInsertScoredCand(s32 arg2, CandItem *items, s32 *next_count, s32 score, s32 prev_idx, DictNode *node, s32 sub_idx);
extern DictNode *Asri_G2pEvalCharRules(Ctx *ctx, void *arg1, s32 step, s32 flag1, u8 *cur_buf, s32 flag0, s32 *flag68);
extern s32 Asri_G2pAppendPhonemes(Ctx *ctx, u16 *dst, void *entry);
extern s32 Asri_G2pFindDuplicatePath(PathHeader *src, u8 *cur_buf, s32 count, s32 stride, s32 flag0);

s32 Asri_G2pViterbiSearch(Ctx *ctx, void *arg1, s32 arg2, s32 arg3,
                  u16 *out_buf, s32 *out_scores, s32 *out_count, u32 *inout_size) {
    DictNode *node;
    s32 i;
    s32 k;
    u32 word_idx;
    CandItem *items = ctx->items;
    s32 ok;
    s32 step;
    s32 cur_count;
    u8 *cur_buf;
    u8 *next_buf;
    s32 num;
    s32 stride;
    s32 flag68;
    s32 next_count;

    ok = 1;
    num = Asri_G2pStrLen(arg1);
    stride = (num * ctx->field_08 + 1) * 2 + 8;
    stride = (s32)((((u32)stride + 3) / 4) * 4);

    Asri_MemSet(items, 0, sizeof(ctx->items));
    Asri_MemSet(ctx->buf0, 0, sizeof(ctx->buf0));
    Asri_MemSet(ctx->buf1, 0, sizeof(ctx->buf1));

    cur_buf = ctx->buf0;
    next_buf = ctx->buf1;
    cur_count = 1;
    step = 0;

    ((PathHeader *)ctx->buf0)->score = 0x377;
    ((PathHeader *)cur_buf)->bonus = 0x377;

    while (ok && step < num) {
        s32 cur_off;

        next_count = 0;
        flag68 = 0;
        node = 0;

        i = 0;
        if (cur_count > 0) {
            cur_off = 0;
            do {
            PathHeader *cur = (PathHeader *)(cur_buf + cur_off);
            if (cur->step > step) {
                Asri_G2pInsertScoredCand(arg2, items, &next_count, cur->score + cur->bonus - 0x377, i, 0, 0);
            } else {
                if (flag68 != 0 || node == 0) {
                    node = Asri_G2pEvalCharRules(ctx, arg1, step, 1, cur_buf, 0, &flag68);
                    if (node == 0) {
                        ok = 0;
                        break;
                    }
                }
                switch ((node->header >> 24) & 0xf) {
                case 0:
                    {
                        for (k = 0; k < ((node->header >> 16) & 0xff); k++) {
                            Asri_G2pInsertScoredCand(arg2, items, &next_count,
                                          cur->score + (s16)node->entries[k] - 0x377,
                                          i, node, k);
                        }
                    }
                    break;
                case 1:
                    Asri_G2pInsertScoredCand(arg2, items, &next_count, cur->score, i, node, 0);
                    break;
                default:
                    ok = 0;
                    break;
                }
            }
            cur_off += stride;
                i++;
            } while (i < cur_count);
        }

        if (!ok) {
            break;
        }

        {
            s32 j;
            for (j = 0; j < (cur_count = next_count); j++) {
                PathHeader *dst = (PathHeader *)(next_buf + j * stride);
                PathHeader *src = (PathHeader *)(cur_buf + items[j].prev_idx * stride);
                u32 copy_len = src->len * 2 + 8;

                if (copy_len + (u32)(j * stride) > 0x428) {
                    return 0;
                }
                Asri_MemCpy(dst, src, copy_len);
                dst->score = items[j].score;

                if (items[j].node != 0) {
                    dst->step += ((items[j].node->header >> 28) & 7) + 1;
                    if (((items[j].node->header >> 24) & 0xf) == 1) {
                        word_idx = (u16)items[j].node->header;
                        dst->bonus = 0x377;
                    } else {
                        s32 entry = items[j].node->entries[items[j].sub_idx];
                        dst->bonus = (s16)entry;
                        word_idx = (u16)(entry >> 16);
                    }
                    dst->len += Asri_G2pAppendPhonemes(ctx, &dst->chars[dst->len], ctx->table_04[word_idx]);
                }
            }
        }

        {
            u8 *tmp = cur_buf;
            cur_buf = next_buf;
            next_buf = tmp;
        }
        step++;
    }

    if (ok) {
        s32 out_n = 0;
        s32 dup;
        for (i = 0; i < cur_count; i++) {
            PathHeader *src = (PathHeader *)(cur_buf + i * stride);
            PathHeader *dst = (PathHeader *)(cur_buf + out_n * stride);
            dup = 0;
            if (src->len == 0) {
                dup = 1;
            } else if (out_n > 0) {
                if (Asri_G2pFindDuplicatePath(src, cur_buf, out_n, stride, 0) != 0) {
                    dup = 1;
                }
            }
            if (!dup) {
                if (out_n != i) {
                    Asri_MemCpy(dst, src, stride);
                }
                dst->chars[dst->len] = 0;
                out_n++;
            }
        }
        cur_count = out_n;
        ok = (out_n > 0) ? 1 : 0;
    }

    if (ok) {
        for (i = 1; i < cur_count; i++) {
            PathHeader *p0 = (PathHeader *)cur_buf;
            PathHeader *pi = (PathHeader *)(cur_buf + i * stride);
            pi->score = pi->score - (p0->score - 0x377);
            if (pi->score < arg3) {
                break;
            }
        }
        cur_count = i;
        ((PathHeader *)cur_buf)->score = 0x377;
    }

    if (ok) {
        s32 total = 1;
        for (i = 0; i < cur_count; i++) {
            PathHeader *pi = (PathHeader *)(cur_buf + i * stride);
            total += pi->len + 1;
        }
        if ((u32)(total * 2) > *inout_size) {
            ok = 0;
        }
    }

    if (ok) {
        s32 pos = 0;
        for (i = 0; i < cur_count; i++) {
            PathHeader *pi = (PathHeader *)(cur_buf + i * stride);
            Asri_MemCpy(out_buf + pos, pi->chars, (pi->len + 1) * 2);
            pos += pi->len + 1;
            if (out_scores != 0) {
                out_scores[i] = pi->score;
            }
        }
        out_buf[pos] = 0;
        if (out_count != 0) {
            *out_count = cur_count;
        }
        if (inout_size != 0) {
            *inout_size = (pos + 1) * 2;
        }
    }

    return ok;
}
