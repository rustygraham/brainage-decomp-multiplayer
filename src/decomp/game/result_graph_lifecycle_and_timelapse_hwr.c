#include "game/ui_framework.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x258];
    s32 pos_x;
    s32 pos_y;
} Spr39;

typedef struct {
    u8 pad0[8];
    s32 state_08;
    s32 sel_0c;
    u8 pad10[8];
    s32 err_h_18;
    s32 err_m_1c;
    s32 cur_q_20;
    u8 pad24[8];
    s32 dh_2c[10];
    s32 dm_54[10];
    u8 pad7c[0x60];
    s32 ok_dc;
    u8 pade0[8];
    s32 ans_h_e8;
    s32 ans_m1_ec;
    s32 ans_m2_f0;
    s32 padf4;
    Spr39 spr_f8;
    u8 pad358[0x358];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    u8 pad6c8[0xe8];
    s32 slot_h_7b0;
    s32 slot_m_7b4;
    u8 pad7b8[0x218];
    void *canvas_9d0;
} Obj39C10;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x420];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    u8 pad6c8[0x308];
    void *canvas_9d0;
} Scene39C10;

extern void *g_AppMode;

extern void GXS_LoadBG3Char(void);
extern void GXS_LoadBGPltt(void);
extern void ResultGraph_LoadAndPlot(Scene39C10 *s);
extern void TimeLapse_CheckAnswer(Obj39C10 *g, s32 dh, s32 dm);
extern void Gfx_LoadSubBg3Scr(void);
extern void AppHeap_FreeObj(void *p);
extern void *AppHeap_AllocObj(u32 sz);
extern void MenuBg_LoadHeaderBelt(void (*a0)(void), s32 a1, void (*a2)(void), s32 a3, s32 a4, s32 a5, void (*a6)(void), void *a7, s32 a8);

static inline void del_67078(void *p) {
    if (p != 0) {
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void GXS_SetVisiblePlane(s32 plane) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | (u32)(plane << 8);
}

void TimeLapse_RenderClearButtons(Obj39C10 *g) {
    SpriteGroup_SelectSprite(&g->spr_f8, 1, 1, (g->sel_0c == 0) ? 0x12 : 0x11);
    g->spr_f8.pos_x = 0xac000;
    g->spr_f8.pos_y = 0x76000;
    SpriteGroup_SubmitSprite(&g->spr_f8);
    SpriteGroup_SelectSprite(&g->spr_f8, 1, 1, (g->sel_0c == 1) ? 0x12 : 0x11);
    g->spr_f8.pos_x = 0x2c000;
    g->spr_f8.pos_y = 0x76000;
    SpriteGroup_SubmitSprite(&g->spr_f8);
}

void TimeLapse_HandleDigitInput(Obj39C10 *g, s32 slot, s32 val) {
    s32 which = 0;
    g->state_08 = 0;
    if (slot == g->slot_h_7b0) {
        g->ans_h_e8 = 0xff;
        if (val > 0x1000 || (val > 9 && val < 100)) {
            if (g->err_h_18 == 0) {
                g->err_h_18++;
            }
        } else {
            g->err_h_18 = 0;
            if (val < 10) {
                g->ans_h_e8 = val;
                which = 1;
            }
        }
    } else if (slot == g->slot_m_7b4) {
        g->ans_m1_ec = 0xff;
        g->ans_m2_f0 = 0xff;
        if (val > 0x1000 || (val > 0x3b && val < 100)) {
            if (g->err_m_1c == 0) {
                g->err_m_1c++;
            }
        } else {
            g->err_m_1c = 0;
            if (g->dm_54[g->cur_q_20] > 9) {
                if (val > 9 && val < 60) {
                    g->ans_m1_ec = val / 10;
                    g->ans_m2_f0 = val % 10;
                    which = 2;
                } else if (val < 10) {
                    g->ans_m2_f0 = val;
                }
            } else {
                if (val < 10) {
                    g->ans_m2_f0 = val;
                    which = 2;
                } else if (g->err_m_1c == 0) {
                    g->err_m_1c++;
                }
            }
        }
    }
    if (which == 1) {
        if (g->dm_54[g->cur_q_20] > 9) {
            if (g->ans_m1_ec > 0 && g->ans_m1_ec < 6) {
                TimeLapse_CheckAnswer(g, g->dh_2c[g->cur_q_20], g->dm_54[g->cur_q_20]);
            }
        } else {
            if (g->ans_m2_f0 < 10) {
                TimeLapse_CheckAnswer(g, g->dh_2c[g->cur_q_20], g->dm_54[g->cur_q_20]);
            }
        }
    } else if (which == 2) {
        if (g->dh_2c[g->cur_q_20] > 0) {
            if (g->ans_h_e8 < 10) {
                TimeLapse_CheckAnswer(g, g->dh_2c[g->cur_q_20], g->dm_54[g->cur_q_20]);
            }
        } else {
            TimeLapse_CheckAnswer(g, g->dh_2c[g->cur_q_20], g->dm_54[g->cur_q_20]);
        }
    }
}

void TimeLapse_CheckAnswer(Obj39C10 *g, s32 dh, s32 dm) {
    s32 wrong = 0;
    if (g->err_h_18 != 0 || g->err_m_1c != 0) {
        return;
    }
    if (dh != 0) {
        if (g->ans_h_e8 != dh) {
            wrong = 1;
        }
    } else {
        if (g->ans_h_e8 > 0 && g->ans_h_e8 < 0xff) {
            wrong = 1;
        }
    }
    if (dm > 9) {
        if (g->ans_m1_ec != dm / 10) {
            wrong = 1;
        }
    }
    if (g->ans_m2_f0 != dm % 10) {
        wrong = 1;
    }
    if (wrong == 0) {
        g->state_08 = 1;
        g->ok_dc = 1;
    } else {
        g->state_08 = 0x28;
        g->ok_dc = 0;
    }
}

Scene39C10 *ResultGraph_Create(Scene39C10 *s) {
    void *p;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->canvas_9d0 = p;
    return s;
}

Scene39C10 *ResultGraph_Destroy(Scene39C10 *s) {
    del_67078(s->canvas_9d0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}

void ResultGraph_InitScene(Scene39C10 *s) {
    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg3Scr, 0, GXS_LoadBG3Char, 0, 0, 1, GXS_LoadBGPltt, g_AppMode, 0);
    s->f6b4 = 0;
    s->f6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    ResultGraph_LoadAndPlot(s);
    TouchBtnMgr_Reset(s->sub_290);
    TouchBtnMgr_AddButton(s->sub_290, 0, 0, 0xe0, 0x80, 0x20, 0x40);
    GXS_SetVisiblePlane(0x1f);
}
