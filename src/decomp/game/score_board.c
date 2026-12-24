#include "game/result_scene.h"
#include "game/engine.h"
#include "sdk/nitro.h"
#include "game/save_system.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
#include "portable_types.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct {
    u32 pad0;
    u16 scores[15][4][3];
    u8 counts[15][4];
} RecordData;

typedef struct {
    RecordData *data;
} RecordWrap;

typedef struct {
    s32 a[3];
} Tbl6CEF8;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x52c];
    s32 f7bc;
    u8 pad7c0[0x14];
    void *obj_7d4;
    u8 sub_7d8[4];
} Scene6CB30;

typedef struct {
    u8 pad0[0x0c];
    s32 count;
    u8 pad10[0x04];
    s32 types[5];
    s32 indices[2][6];
    u8 pad58[0x14];
} Entry_0206cd40;

typedef struct {
    Entry_0206cd40 entries[2];
    u8 pad_d8[0x0c];
    u8 *base;
} Ctx_0206cd40;

typedef struct {
    u32 ptrs[3][6];
} Table_0206cd40;

typedef struct {
    s32 count;
    s32 pad04;
    s32 f_08[5];
    s32 f_1c[3][6];
    u16 f_64[4];
} Entry6C;

typedef struct {
    s32 f_00;
    s32 pad04;
    s32 pad08;
    Entry6C entries[2];
    u8 *f_e4;
    u8 *f_e8[16];
} Obj6C;

extern const char data_020cfe04[];
extern const char data_020cfe28[];
extern const char data_020cfe50[];
extern const char data_020cfe78[];
extern const char data_020cfe9c[];
extern const char data_020cfed0[];
extern const char data_020cff08[];
extern const char data_020cff40[];
extern const char data_020cff74[];
extern const char data_020cffa4[];
extern const char data_020cffd4[];
extern const char data_020d0000[];
extern const char data_020d0030[];
extern const char data_020d0060[];
extern RecordWrap *g_RankingsSave;
extern void RankingsSave_GetTopThree(RecordData *d, s32 game_id, u16 *slots, u16 *vals);
extern void FileLoader_ReadSlice(const char *path, u32 off, void *dst, u32 sz);
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 sz, s32 arg);
void ScoreBoard_FormatPageScores(ScoreBoardMgr *m, s32 kind);
void ScoreBoard_BuildPage(ScoreBoardMgr *m, s32 kind, ScoreBoardPage *grp);
extern const Tbl6CEF8 data_020c75ec;
extern s32 Locale_GetLanguage(s32 arg);
extern const Table_0206cd40 data_020c7658;

/* --- score_board_core.c --- */
void ScoreBoard_Construct(ScoreBoardMgr *m) {
    s32 i;
    m->digitTileBuf = 0;
    for (i = 0; i < 4; i++) {
        m->slotSigBufs[i] = 0;
    }
}

ScoreBoardMgr *ScoreBoard_Destroy(ScoreBoardMgr *m) {
    s32 i;
    if (m->digitTileBuf != 0) {
        AppHeap_Free(m->digitTileBuf);
    }
    for (i = 0; i < 4; i++) {
        if (m->slotSigBufs[i] != 0) {
            AppHeap_Free(m->slotSigBufs[i]);
        }
    }
    return m;
}

void ScoreBoard_Init(ScoreBoardMgr *m, s32 cur_slot, s32 game_id, s32 cur_score) {
    s32 i;
    m->curSlot = cur_slot;
    m->gameId = game_id;
    m->curScore = cur_score;
    m->digitTileBuf = AppHeap_Alloc(0x1000, 0);
    FileLoader_ReadSlice(data_020cfe04, 0, m->digitTileBuf, 0x1000);
    for (i = 0; i < 4; i++) {
        m->slotSigBufs[i] = AppHeap_Alloc(0x4000, 0);
        DC_FlushRange(m->slotSigBufs[i], 0x4000);
        if (SaveSystem_RenderSignatureThumbnail(i, m->slotSigBufs[i]) != 0) {
            DC_FlushRange(m->slotSigBufs[i], 0x4000);
        } else {
            AppHeap_Free(m->slotSigBufs[i]);
            m->slotSigBufs[i] = 0;
        }
    }
    ScoreBoard_BuildPage(m, 0, &m->pages[0]);
    ScoreBoard_BuildPage(m, 1, &m->pages[1]);
}

void ScoreBoard_BuildPage(ScoreBoardMgr *m, s32 kind, ScoreBoardPage *grp) {
    s32 i;
    if (kind != 0) {
        grp->count = g_RankingsSave->data->counts[m->gameId][m->curSlot];
        for (i = grp->count - 1; i >= 0; i--) {
            grp->scores[i] = g_RankingsSave->data->scores[m->gameId][m->curSlot][i];
        }
    } else {
        RankingsSave_GetTopThree(g_RankingsSave->data, m->gameId, grp->slots, grp->scores);
        grp->count = 0;
        for (i = 0; i < 3; i++) {
            if (grp->slots[i] != 0) {
                grp->count++;
            }
        }
    }
    grp->placedRank = -1;
    for (i = 0; i < grp->count; i++) {
        if ((kind != 0 && (u16)m->curScore == grp->scores[i]) ||
            (kind == 0 && (u16)m->curScore == grp->scores[i] && m->curSlot == (s32)grp->slots[i] - 1)) {
            grp->placedRank = i + 1;
        }
    }
    ScoreBoard_FormatPageScores(m, kind);
}

/* --- score_board_format_scores.c --- */
void ScoreBoard_FormatPageScores(ScoreBoardMgr *s, s32 idx) {
    s32 tie[3];
    Tbl6CEF8 tbl = data_020c75ec;
    s32 lang;
    s32 count;
    s32 val;
    s32 *f08;

    lang = Locale_GetLanguage(-1);
    count = s->pages[idx].count;
    f08 = s->pages[idx].formatIds;

    {
        s32 i;
        for (i = 0; i < 3; i++) {
            f08[i] = -1;
        }
    }
    {
        s32 i;
        for (i = 0; i < 3; i++) {
            f08[i] = -1;
            tie[i] = 0;
        }
    }

    {
        s32 i;
        for (i = 0; i < count; i++) {
            s32 *dig = s->pages[idx].digits[i];
            val = s->pages[idx].scores[i];
            if (i < count - 1) {
                s32 next = s->pages[idx].scores[i + 1];
                s32 s1 = (val / 60) % 60;
                s32 s2 = (next / 60) % 60;
                s32 m1 = val / 3600;
                s32 m2 = next / 3600;
                if (m1 == m2 && s1 == s2) {
                    tie[i] = 1;
                    tie[i + 1] = 1;
                }
            }
            {
                s32 j;
                for (j = 0; j < 6; j++) {
                    dig[j] = -1;
                }
            }
            switch (s->gameId) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 5:
            case 6:
            case 10:
            case 12:
            case 13:
                {
                    s32 m = val / 3600;
                    s32 sec = (val / 60) % 60;
                    s32 cs = (val == 0x8c9f) ? 99 : ((val % 60) * 100) / 60;
                    if (m > 0) {
                        if (sec >= 10) {
                            f08[i] = tbl.a[i] + (tie[i] ? 6 : 2);
                        } else {
                            f08[i] = tbl.a[i] + (tie[i] ? 7 : 3);
                        }
                    } else {
                        if (sec >= 10) {
                            f08[i] = tbl.a[i] + (tie[i] ? 8 : 4);
                        } else {
                            f08[i] = tbl.a[i] + (tie[i] ? 9 : 5);
                        }
                    }
                    if (lang == 2 || lang == 4) {
                        f08[i] += 0x10;
                    }
                    dig[0] = m / 10;
                    dig[1] = m % 10;
                    dig[2] = sec / 10;
                    dig[3] = sec % 10;
                    if (tie[i] != 0) {
                        dig[4] = cs / 10;
                        dig[5] = cs % 10;
                    }
                }
                break;
            case 4:
                {
                    s32 t = val / 10;
                    if (t >= 10) {
                        f08[i] = tbl.a[i] + 0x1a;
                    } else {
                        f08[i] = tbl.a[i] + 0x1b;
                    }
                    if (lang == 2) {
                        f08[i] += 2;
                    } else if (lang == 4) {
                        f08[i] += 4;
                    }
                    dig[0] = t / 10;
                    dig[1] = t % 10;
                    dig[2] = val % 10;
                }
                break;
            case 8:
                f08[i] = tbl.a[i] + 0x20;
                dig[1] = val;
                break;
            case 14:
                if (val >= 10) {
                    f08[i] = tbl.a[i] + 0x2b;
                } else {
                    f08[i] = tbl.a[i] + 0x2c;
                }
                dig[0] = val / 10;
                dig[1] = val % 10;
                break;
            case 7:
                if (val >= 10) {
                    f08[i] = tbl.a[i] + 0x21;
                } else {
                    f08[i] = tbl.a[i] + 0x22;
                }
                f08[i] += lang * 2;
                dig[0] = val / 100;
                dig[1] = (val / 10) % 10;
                dig[2] = val % 10;
                break;
            case 11:
                {
                    s32 m = val / 3600;
                    s32 sec = (val / 60) % 60;
                    s32 cs = ((val % 60) * 100) / 60;
                    if (m > 0) {
                        if (sec >= 10) {
                            f08[i] = tbl.a[i] + (tie[i] ? 6 : 2);
                        } else {
                            f08[i] = tbl.a[i] + (tie[i] ? 7 : 3);
                        }
                    } else {
                        if (sec >= 10) {
                            f08[i] = tbl.a[i] + (tie[i] ? 8 : 4);
                        } else {
                            f08[i] = tbl.a[i] + (tie[i] ? 9 : 5);
                        }
                    }
                    if (lang == 2 || lang == 4) {
                        f08[i] += 0x10;
                    }
                    dig[0] = m / 10;
                    dig[1] = m % 10;
                    dig[2] = sec / 10;
                    dig[3] = sec % 10;
                    if (tie[i] != 0) {
                        dig[4] = cs / 10;
                        dig[5] = cs % 10;
                    }
                }
                break;
            }
        }
    }
}

/* --- score_board_format_ids.c --- */
static inline void del_6b078(void *p) {
    if (p != 0) {
        TextMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

s32 ScoreBoard_GetPageFormatIds(ScoreBoardMgr *s, s32 idx, s32 *out) {
    s32 i;
    for (i = 0; i < 3; i++) {
        out[i] = s->pages[idx].formatIds[i];
    }
    return s->pages[idx].count;
}

s32 ScoreBoard_GetEntryFormatId(ScoreBoardMgr *s, s32 idx, s32 j) {
    return s->pages[idx].formatIds[j];
}

/* --- score_board_digits.c --- */
void ScoreBoard_LoadScoreDigitSprites(Ctx_0206cd40 *ctx, s32 idx) {
    Table_0206cd40 tbl = data_020c7658;
    u8 *base1;
    s32 count;
    s32 i;
    Entry_0206cd40 *entry;
    u8 *base0;
    u8 *srcBase;
    s32 j, k;

    entry = &ctx->entries[idx];
    base0 = ctx->base;
    count = entry->count;
    base1 = base0 + 0x800;

    for (i = 0; i < count; i++) {
        s32 type = entry->types[i];
        srcBase = base0;
        if (type == 6 || type == 0x34 || type == 0x62 || type == 7 || type == 0x35 || type == 0x63) {
            srcBase = base1;
        }
        for (j = 0; j < 6; j++) {
            s32 *row = ((s32 (*)[6])((u8 *)ctx + 0x28 + idx * (s32)sizeof(Entry_0206cd40)))[i];
            if (row[j] != -1) {
                for (k = 0; k < 2; k++) {
                    GXS_LoadOBJ(srcBase + row[j] * 0x60 + k * 0x400, (u32)(k * 0x400 + tbl.ptrs[i][j]), 0x60);
                }
            }
        }
    }
}

/* --- score_board_signatures.c --- */
static inline u8 *GetSubObjCharPtr(void) {
    return HW_DB_OBJ_VRAM_U8;
}

void ScoreBoard_LoadSignatureSprites(Obj6C *s, s32 idx) {
    s32 count = s->entries[idx].count;
    s32 i;
    s32 m;

    MI_DmaFill32(GXi_DmaId, GetSubObjCharPtr() + 0x1000, 0, 0x2000);
    for (i = 0; i < 8; i++) {
        MI_DmaFill32(GXi_DmaId, GetSubObjCharPtr() + 0x13c0 + i * 0x400, 0x11111111, 0x40);
    }

    for (m = 0; m < count; m++) {
        s32 slot;
        if (idx != 0) {
            slot = s->f_00;
        } else {
            slot = s->entries[idx].f_64[m] - 1;
        }
        if (s->f_e8[slot] != 0) {
            s32 j;
            for (j = 0; j < 14; j++) {
                s32 off = 0x1000 + m * 0x140 + (j % 8) * 0x400;
                GXS_LoadOBJ(
                    s->f_e8[slot] + j * 0x400,
                    off + (j / 8) * 0xa0,
                    0xa0
                );
            }
        }
    }
}
