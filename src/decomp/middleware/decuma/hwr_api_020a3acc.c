typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct StrokeItem {
    u8 pad[0x8c];
    u32 id;
    void *data;
} StrokeItem;

typedef struct StrokeBlock {
    StrokeItem *items[6];
    u8 count;
} StrokeBlock;

typedef struct RecogNode {
    struct RecogNode *child[3];
    StrokeBlock *block;
    u8 pad[0x14];
    u16 score;
    u8 has_child;
    u8 child_idx;
} RecogNode;

typedef struct BBoxPt {
    s16 x;
    s16 y;
} BBoxPt;

typedef struct StrokeBBox {
    BBoxPt pts[37];
    u8 min_x;
    u8 max_x;
    u8 min_y;
    u8 max_y;
} StrokeBBox;

typedef struct HwrSession {
    u8 pad0[0x3390];
    RecogNode *nodes[0x12];
    u8 pool[0x60c8];
    u32 node_pool_hdr;
    RecogNode *root;
    s16 count;
    u8 pad1[0xe];
    u32 active;
    u8 pad2[0x1c];
    void *dict;
} HwrSession;

extern s32 DecumaWord_GetNodeByIndex(HwrSession *s, s32 mode, s32 idx, RecogNode **out);
extern s32 DecumaWord_GetNodeCandidateStr(HwrSession *s, s32 mode, s32 idx, u16 *buf, s32 buf_len, s32 *out_len, u16 *out_score, s32 flag);
extern s32 DecumaWord_ValidateSession(HwrSession *s);
extern void DecumaWord_FreeStrokeBuf(void *pool, void *data);
extern s32 DecumaWord_NodeGetTotalScore(RecogNode *n);
extern s32 DecumaWord_NodeFormatSymbol(u16 *buf, RecogNode *n, s32 cap, s32 a3, s32 a4);
extern void DecumaWord_FreeRecogNode(void *pool, RecogNode *n);
extern s32 DecumaWord_GetWorkBufSize(void);
extern s32 DecumaWord_IsValidCategoryTable(void *dict);

s32 Decuma_GetCandidateResult(HwrSession *s, s32 mode, s32 idx, u16 *buf, s32 buf_len, s32 *out_len, u16 *out_score) {
    return DecumaWord_GetNodeCandidateStr(s, mode, idx, buf, buf_len, out_len, out_score, 1);
}

s32 Decuma_GetCandidateStrokeCount(HwrSession *s, s32 mode, s32 idx, s32 *out) {
    RecogNode *node;
    s32 val = -1;
    s32 err = DecumaWord_GetNodeByIndex(s, mode, idx, &node);
    if (err == 0) {
        val = DecumaWord_NodeGetTotalScore(node);
    }
    if (out != 0) {
        *out = val;
    }
    return err;
}

s32 Decuma_GetCandidateStrokeIds(HwrSession *s, s32 mode, s32 idx, u32 *out_ids, s32 *out_cnt) {
    RecogNode *node;
    s32 cnt = 0;
    s32 err = DecumaWord_GetNodeByIndex(s, mode, idx, &node);
    if (err != 0) {
        return err;
    }
    if (err == 0 && out_ids == 0) {
        err = 10;
    }
    if (err == 0) {
        s32 i;
        StrokeBlock *blk = node->block;
        cnt = blk->count;
        for (i = 0; i < cnt; i++) {
            *out_ids++ = blk->items[i]->id;
        }
    }
    if (out_cnt != 0) {
        *out_cnt = cnt;
    } else {
        err = 10;
    }
    return err;
}

s32 Decuma_GetSessionSize(void) {
    return DecumaWord_GetWorkBufSize() + 0x94e0;
}

s32 DecumaWord_ValidateSession(HwrSession *s) {
    if (s == 0) {
        return 2;
    }
    if (s->active != 1) {
        return 1;
    }
    if (s->dict != 0 && DecumaWord_IsValidCategoryTable(s->dict) == 0) {
        return 0xcb;
    }
    return 0;
}

s32 DecumaWord_GetNodeCandidateStr(HwrSession *s, s32 mode, s32 idx, u16 *buf, s32 buf_len, s32 *out_len, u16 *out_score, s32 flag) {
    RecogNode *node;
    s32 total = 0;
    s32 err;
    if (out_len != 0) {
        *out_len = 0;
    }
    if (buf != 0 && buf_len <= 0) {
        return 0x13;
    }
    err = DecumaWord_GetNodeByIndex(s, mode, idx, &node);
    if (err == 0) {
        if (out_score != 0) {
            *out_score = node->score;
        }
        total += DecumaWord_NodeFormatSymbol(buf, node, buf_len, 0, flag);
        if (buf != 0) {
            if (total < buf_len) {
                buf[total] = 0;
            } else {
                s32 last = buf_len - 1;
                buf[last] = 0;
                if (out_len != 0) {
                    *out_len = last;
                }
                return 0x13;
            }
        }
    } else {
        if (buf != 0) {
            buf[0] = 0;
        }
        if (out_score != 0) {
            *out_score = 0;
        }
    }
    if (out_len != 0) {
        *out_len = total;
    }
    return err;
}

s32 DecumaWord_FormatCommittedString(HwrSession *s, u16 *buf, s32 cap) {
    s32 i;
    s32 total = 0;
    for (i = 1; i < s->count; i++) {
        total += DecumaWord_NodeFormatSymbol(&buf[total], s->nodes[i], cap - total, 1, 0);
    }
    if (s->count > 0) {
        total += DecumaWord_NodeFormatSymbol(&buf[total], s->root, cap - total, 1, 0);
    }
    if (total < cap) {
        buf[total] = 0;
    }
    return total;
}

s32 DecumaWord_CheckStrokeSpan(StrokeBBox *b) {
    if (b->pts[b->max_x].x - b->pts[b->min_x].x > 1000 ||
        b->pts[b->max_y].y - b->pts[b->min_y].y > 1000) {
        return 0x12;
    }
    return 0;
}

void DecumaWord_ClearCommittedNodes(HwrSession *s) {
    s32 i;
    RecogNode *n;
    s32 j;
    for (i = 0; i < s->count; i++) {
        StrokeBlock *blk;
        n = s->nodes[i];
        blk = n->block;
        if (blk != 0) {
            for (j = 0; j < blk->count; j++) {
                DecumaWord_FreeStrokeBuf(s->pool, blk->items[j]->data);
            }
        }
        DecumaWord_FreeRecogNode(&s->node_pool_hdr, n);
        s->nodes[i] = 0;
    }
    s->count = 0;
}

s32 DecumaWord_GetNodeByIndex(HwrSession *s, s32 mode, s32 idx, RecogNode **out) {
    s32 err = DecumaWord_ValidateSession(s);
    RecogNode *node = 0;
    if (err == 0 && out == 0) {
        err = 10;
    }
    if (err != 0) {
        return err;
    }
    switch (mode) {
    case 0:
        if (idx >= 0 && idx < s->count - 1) {
            node = s->nodes[idx + 1];
        } else if (idx == s->count - 1) {
            node = s->root;
        } else {
            err = 0x17;
            node = 0;
        }
        break;
    case 1:
        if (idx < 0) {
            err = 0x17;
        } else {
            s32 k = -1;
            node = s->root;
            while (node->has_child != 0 && k < idx) {
                node = node->child[node->child_idx];
                k++;
            }
            if (k != idx) {
                err = 0x17;
                node = 0;
            }
        }
        break;
    default:
        err = 300;
        break;
    }
    *out = node;
    return err;
}
