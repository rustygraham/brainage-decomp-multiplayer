#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/recognition.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/profile_scenes.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct {
    u8 base_00[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x24];
    u8 btn_290[0x420];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    s32 f6cc;
    s32 f6d0;
    s32 f6d4;
    DocDialog *f6d8;
    s32 mode_6dc;
    DocDialog *obj_6e0;
    void *obj_6e4;
    void *obj_6e8;
    s32 pad6ec;
    s32 pad6f0;
    s32 f6f4;
    s32 f6f8;
} Scene35;

typedef struct SaveBirthday {
    u16 year;
    u8 month;
    u8 day;
} SaveBirthday;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x410];
    s32 f6a0;
    s32 f6a4;
    u8 pad6a8[0x28];
    s32 f6d0;
    void *obj_6d4;
    s32 f6d8;
    u8 pad6dc[0xc];
    HwrMgr *obj_6e8;
    s32 pad6ec;
    s32 slot_6f0;
    s32 tens_6f4;
    s32 ones_6f8;
} Obj347EC;

typedef struct {
    u8 pad0[0x290];
    TouchBtnMgr btnMgr;
    u8 pad_6b0[0x20];
    s32 field_6d0;
    u8 pad1[0x6e8 - 0x6d4];
    HwrMgr *hwr;
    u32 pad_6ec;
    s32 field_6f0;
    s32 field_6f4;
    s32 field_6f8;
} Struct_02034b84;

extern s8 data_020c98b8[];
extern s8 data_020c98dc[];
extern s8 data_020c98fc[];
extern s8 data_020c991c[];
extern s8 data_020c9938[];
extern void Gfx_SetSubBg2Offset(int x, int y);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern void HwrMgr_ResetAll(void *m);
extern DocDialog *DocDialog_Create(void *p, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern const SaveDate g_CurrentDate;
extern SaveBirthday **g_ProfileHeaderSaves[5];
extern const MonthDaysTable g_DaysPerMonthTable;

/* --- birthday_entry_lifecycle.c --- */
Scene35 *BirthdayEntry_Create(Scene35 *s, s32 mode) {
    s32 param;
    void *p;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btn_290);
    switch (mode) {
    case 0:
        param = (g_CurSceneId == SCENE_BIRTHDAY_ENTRY_YEAR) ? 0xc : 0x14;
        break;
    case 1:
        param = 0xd;
        break;
    case 2:
        param = 0xe;
        break;
    }
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->obj_6e4 = p;
    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, param, 0, 4, 1, 0, 1, 1);
    }
    s->obj_6e0 = (DocDialog *)p;
    p = AppHeap_AllocObj(0x238);
    if (p != 0) {
        p = HwrMgr_Create(p, 2);
    }
    s->obj_6e8 = p;
    s->mode_6dc = mode;
    return s;
}

Scene35 *BirthdayEntry_Destroy(Scene35 *s) {
    if (s->obj_6e0 != 0) {
        DocDialog *p = s->obj_6e0;
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
    if (s->obj_6e4 != 0) {
        void *p = s->obj_6e4;
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
    if (s->obj_6e8 != 0) {
        void *p = s->obj_6e8;
        HwrMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->btn_290);
    SpriteGroup_Destroy(s);
    return s;
}

void BirthdayEntry_InitScene(Scene35 *s) {
    u16 *buf;
    s32 y, x;
    u16 pal0, pal1;

    DocDialog_Init(s->obj_6e0);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG1CharPtr(), 0, 0x8000);
    Gfx_SetSubBg2Offset(0, 0);
    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            buf[y * 32 + x] = (u16)((y * 32 + x) | 0xf000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadMainBg3Scr(buf, 0, 0x800);
    Gfx_LoadSubBg1Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);
    FileLoader_LoadWithCallback(data_020c98b8, Gfx_LoadSubBg0Scr, 0, 0, 0);
    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020c98dc, data_020c98fc);
    SpriteGroup_LoadSlot(s, 1, 1, data_020c991c, data_020c9938);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    Canvas_Init(s->obj_6e4, 2, 1, 0);
    TouchBtnMgr_Reset(s->btn_290);
    if (s->mode_6dc == 0) {
        TouchBtnMgr_AddButton(s->btn_290, 0, 0, 0x60, 0, 0x30, 0x28);
        TouchBtnMgr_AddButton(s->btn_290, 1, 1, 0x18, 0x60, 0x18, 0x60);
    } else {
        TouchBtnMgr_AddButton(s->btn_290, 0, 1, 0x18, 0x60, 0x18, 0x60);
    }
    TouchBtnMgr_AttachCanvas(s->btn_290, s->obj_6e4);
    s->f6b4 = 0;
    s->f6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    s->f6cc = 0;
    s->f6d0 = 0;
    s->f6d4 = 0;
    s->f6d8 = 0;
    s->f6f4 = 0xff;
    s->f6f8 = 0xff;
    switch (s->mode_6dc) {
    case 0:
        s->obj_6e0->birthdayMode = 1;
        break;
    case 1:
        s->obj_6e0->birthdayMode = 2;
        break;
    case 2:
        s->obj_6e0->birthdayMode = 3;
        break;
    }
    HwrMgr_ResetAll(s->obj_6e8);
    pal0 = 0x7fff;
    pal1 = 0;
    GXS_LoadBGPltt(&pal0, 0, 2);
    GXS_LoadBGPltt(&pal1, 0x1e2, 2);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1700u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1700u;
}

/* --- birthday_entry_update.c --- */
typedef void (*LoaderCb)(const void *, u32, u32);

extern void BirthdayEntry_RenderFrame(BirthdayEntryScene *s);
void BirthdayEntry_PollYearInput(void *arg);
void BirthdayEntry_PollMonthInput(void *arg);
void BirthdayEntry_PollDayInput(void *arg);
extern s32 HwrMgr_AddSlot(void *m, s32 kind, s32 x, s32 y, s32 w, s32 h, s32 topY, s32 botY);

extern const char data_020c9894[];

void BirthdayEntry_HandleButton(BirthdayEntryScene *s);

void BirthdayEntry_Update(BirthdayEntryScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    BirthdayEntry_RenderFrame(s);
    DocDialog_Update(s->docDialog);
    if (s->state == 1) {
        Canvas_Update(s->field_6e4);
        if (s->field_6dc == 0) {
            BirthdayEntry_PollYearInput(s);
            s->docDialog->birthdayDigits[0] = s->field_6d8;
            s->docDialog->birthdayDigits[1] = s->field_6f4;
            s->docDialog->birthdayDigits[2] = s->field_6f8;
        } else if (s->field_6dc == 1) {
            BirthdayEntry_PollMonthInput(s);
            s->docDialog->birthdayDigits[3] = s->field_6f4;
            s->docDialog->birthdayDigits[4] = s->field_6f8;
        } else if (s->field_6dc == 2) {
            BirthdayEntry_PollDayInput(s);
            s->docDialog->birthdayDigits[5] = s->field_6f4;
            s->docDialog->birthdayDigits[6] = s->field_6f8;
        }
    }

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                s->state = 0x64;
                s->timer = -1;
                TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
                s->btnKeyMask = 0xcf3;
                s->btnKeyId = 2;
                break;
            case 0:
                break;
            }
        }
        break;
    case 0x64:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn == 2) {
            switch (s->docDialog->textState == 1) {
            default:
                DocDialog_AdvancePage(s->docDialog);
                s->field_6c4 = btn;
                s->field_6c0 = 0x14;
                Audio_PlaySfx(0x13);
                break;
            case 0:
                break;
            }
        }
        switch (s->docDialog->textState == 4) {
        default:
            s->field_6c4 = -1;
            s->field_6d4 = 1;
            TouchBtnMgr_RemoveButton(s->btnMgr, 2);
            Canvas_AddDrawRect(s->field_6e4, 0x3e, 0x2d, 0x93, 0x8c);
            s->field_6f0 = HwrMgr_AddSlot(s->field_6e8, 0, 0x3e, 0x2d, 0xd0, 0xb9, 0x60, 0x90);
            s->state = 1;
            s->timer = -1;
            FileLoader_LoadWithCallback(data_020c9894, Gfx_LoadSubBg0Scr, 0, 0, 0);
            break;
        case 0:
            break;
        }
        if (s->field_6c0 == 0) {
            s->field_6c4 = -1;
        }
        s->field_6c0 = Math_MaxInt(s->field_6c0 - 1, 0);
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->field_6c4 = btn;
            s->field_6cc = 1;
            BirthdayEntry_HandleButton(s);
        }
        break;
    case 2:
        {
            s32 prev = s->field_6cc;
            s->field_6cc = (btn != -1);
            if (prev != s->field_6cc) {
                SpriteGroup_ResetSlotAnims(s, 1, 0);
            }
        }
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                g_NextSceneId = s->field_6c8;
                break;
            case 0:
                break;
            }
        }
        break;
    case 4:
        {
            s32 prev = s->field_6cc;
            s->field_6cc = (btn != -1);
            if (prev != s->field_6cc) {
                s->state = 1;
                s->field_6c4 = btn;
            }
        }
        break;
    }

    s->timer++;
    {
        void *src = Canvas_GetPixelBuffer(s->field_6e4);
        MI_DmaCopy32(GXi_DmaId, src, G2S_GetBG1CharPtr(), 0x6000);
    }
}

void BirthdayEntry_HandleButton(BirthdayEntryScene *s) {
    switch (s->field_6dc) {
    case 0:
        if (s->field_6c4 == 0) {
            s->field_6d8 ^= 1;
            Audio_PlaySfx(0x1a);
            TouchBtnMgr_RemoveButton(s->btnMgr, 0);
            if (s->field_6d8 == 0) {
                TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0x60, 0, 0x30, 0x28);
                if (s->field_6f4 < 0xa && s->field_6f8 < 0xa) {
                    s->field_6d0 = 1;
                    TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
                    s->btnKeyMask = 0xcf3;
                    s->btnKeyId = 2;
                }
            } else {
                TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0x70, 0, 0x30, 0x28);
                if (s->field_6d0 != 0) {
                    SaveDate d = g_CurrentDate;
                    if (d.year <= (u32)(s->field_6f4 * 10 + s->field_6f8)) {
                        s->field_6d0 = 0;
                        TouchBtnMgr_RemoveButton(s->btnMgr, 2);
                    }
                }
            }
        } else if (s->field_6c4 == 1) {
            s->state = 4;
            s->field_6d0 = 0;
            Canvas_Clear(s->field_6e4, 0);
            TouchBtnMgr_RemoveButton(s->btnMgr, 2);
            HwrMgr_ClearAllSlots(s->field_6e8);
            s->field_6f4 = 0xff;
            s->field_6f8 = 0xff;
            Audio_PlaySeq(0x16);
        } else if (s->field_6c4 == 2) {
            if (s->field_6d0 == 0) {
                s->field_6c4 = -1;
            } else {
                s32 base;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                base = (s->field_6d8 != 0) ? 2000 : 1900;
                (*g_ProfileHeaderSaves[4])->year = (u16)(base + s->field_6f4 * 10 + s->field_6f8);
                s->field_6c8 = 0x3e;
                Audio_PlaySeq(0x11);
            }
        }
        break;
    case 1:
        if (s->field_6c4 == 0) {
            s->state = 4;
            s->field_6d0 = 0;
            Canvas_Clear(s->field_6e4, 0);
            TouchBtnMgr_RemoveButton(s->btnMgr, 1);
            HwrMgr_ClearAllSlots(s->field_6e8);
            s->field_6f4 = 0xff;
            s->field_6f8 = 0xff;
            Audio_PlaySeq(0x16);
        } else if (s->field_6c4 == 1) {
            if (s->field_6d0 == 0) {
                s->field_6c4 = -1;
            } else {
                s32 val;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                if (s->field_6f4 < 1 || s->field_6f4 == 0xff) {
                    val = s->field_6f8;
                } else {
                    val = s->field_6f4 * 10 + s->field_6f8;
                }
                (*g_ProfileHeaderSaves[4])->month = (u8)val;
                s->field_6c8 = 0x3f;
                Audio_PlaySeq(0x11);
            }
        }
        break;
    case 2:
        if (s->field_6c4 == 0) {
            s->state = 4;
            s->field_6d0 = 0;
            Canvas_Clear(s->field_6e4, 0);
            TouchBtnMgr_RemoveButton(s->btnMgr, 1);
            HwrMgr_ClearAllSlots(s->field_6e8);
            s->field_6f4 = 0xff;
            s->field_6f8 = 0xff;
            Audio_PlaySeq(0x16);
        } else if (s->field_6c4 == 1) {
            if (s->field_6d0 == 0) {
                s->field_6c4 = -1;
            } else {
                s32 val;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                if (s->field_6f4 < 1 || s->field_6f4 == 0xff) {
                    val = s->field_6f8;
                } else {
                    val = s->field_6f4 * 10 + s->field_6f8;
                }
                (*g_ProfileHeaderSaves[4])->day = (u8)val;
                s->field_6c8 = 0x40;
                Audio_PlaySeq(0x11);
            }
        }
        break;
    }
}

/* --- birthday_entry_poll_month_year.c --- */
void BirthdayEntry_PollYearInput(void *arg) {
    Obj347EC *s = (Obj347EC *)arg;
    s32 idx;
    if (HwrMgr_Update(s->obj_6e8, &idx, 1) == 0) {
        return;
    }
    if (idx == s->slot_6f0) {
        s->tens_6f4 = s->obj_6e8->slots[idx].resultVal / 10;
        s->ones_6f8 = s->obj_6e8->slots[idx].resultVal % 10;
    }
    if (s->tens_6f4 > 9) {
        s->tens_6f4 = 0xffff;
        s->ones_6f8 = 0xffff;
    }
    if (s->f6d8 == 0) {
        if (s->tens_6f4 >= 0 && s->tens_6f4 < 10 && s->ones_6f8 >= 0 && s->ones_6f8 < 10) {
            s->f6d0 = 1;
            TouchBtnMgr_AddButton(s->sub_290, 2, 0, 0xe0, 0x80, 0x20, 0x40);
            s->f6a4 = 0xcf3;
            s->f6a0 = 2;
        } else {
            s->f6d0 = 0;
            TouchBtnMgr_RemoveButton(s->sub_290, 2);
        }
    } else {
        SaveDate d = g_CurrentDate;
        if (d.year <= (u32)(s->tens_6f4 * 10 + s->ones_6f8)) {
            s->f6d0 = 0;
            TouchBtnMgr_RemoveButton(s->sub_290, 2);
        } else {
            s->f6d0 = 1;
            TouchBtnMgr_AddButton(s->sub_290, 2, 0, 0xe0, 0x80, 0x20, 0x40);
            s->f6a4 = 0xcf3;
            s->f6a0 = 2;
        }
    }
}

void BirthdayEntry_PollMonthInput(void *arg) {
    Obj347EC *s = (Obj347EC *)arg;
    s32 idx;
    if (HwrMgr_Update(s->obj_6e8, &idx, 1) == 0) {
        return;
    }
    if (idx == s->slot_6f0) {
        s->tens_6f4 = s->obj_6e8->slots[idx].resultVal / 10;
        s->ones_6f8 = s->obj_6e8->slots[idx].resultVal % 10;
    }
    if (s->tens_6f4 > 9) {
        s->tens_6f4 = 0xffff;
        s->ones_6f8 = 0xffff;
    }
    if (s->tens_6f4 == 0xff) {
        if (s->ones_6f8 > 0 && s->ones_6f8 < 10) {
            s->f6d0 = 1;
            TouchBtnMgr_AddButton(s->sub_290, 1, 0, 0xe0, 0x80, 0x20, 0x40);
        } else {
            s->f6d0 = 0;
            TouchBtnMgr_RemoveButton(s->sub_290, 1);
        }
    } else {
        s32 m = s->tens_6f4 * 10 + s->ones_6f8;
        if (m > 0 && m < 13) {
            s->f6d0 = 1;
            TouchBtnMgr_AddButton(s->sub_290, 1, 0, 0xe0, 0x80, 0x20, 0x40);
        } else {
            s->f6d0 = 0;
            TouchBtnMgr_RemoveButton(s->sub_290, 1);
        }
    }
}

/* --- birthday_entry_poll_day.c --- */
void BirthdayEntry_PollDayInput(void *arg) {
    Struct_02034b84 *s = (Struct_02034b84 *)arg;
    s32 slot;

    if (HwrMgr_Update(s->hwr, &slot, 1) == 0) {
        return;
    }

    if (slot == s->field_6f0) {
        s->field_6f4 = s->hwr->slots[slot].resultVal / 10;
        s->field_6f8 = s->hwr->slots[slot].resultVal % 10;
    }

    if (s->field_6f4 > 9) {
        s->field_6f4 = 0xffff;
        s->field_6f8 = 0xffff;
    }

    if (s->field_6f4 == 0xff) {
        if (s->field_6f8 > 0 && s->field_6f8 < 10) {
            s->field_6d0 = 1;
            TouchBtnMgr_AddButton(&s->btnMgr, 1, 0, 0xe0, 0x80, 0x20, 0x40);
        } else {
            s->field_6d0 = 0;
            TouchBtnMgr_RemoveButton(&s->btnMgr, 1);
        }
    } else {
        SaveBirthday *date = *g_ProfileHeaderSaves[4];
        s32 year = date->year;
        s32 month = date->month;
        MonthDaysTable days = g_DaysPerMonthTable;
        s32 day = s->field_6f4 * 10 + s->field_6f8;
        s32 max_day = days.days[month - 1];

        if ((year % 4) == 0 && year != 1900 && month == 2) {
            max_day++;
        }

        if (day > 0 && day <= max_day) {
            s->field_6d0 = 1;
            TouchBtnMgr_AddButton(&s->btnMgr, 1, 0, 0xe0, 0x80, 0x20, 0x40);
        } else {
            s->field_6d0 = 0;
            TouchBtnMgr_RemoveButton(&s->btnMgr, 1);
        }
    }
}
