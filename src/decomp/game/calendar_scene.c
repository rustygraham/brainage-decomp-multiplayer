#include "game/ui_framework.h"
#include "game/calendar.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/save_system.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct {
    u8 pad_00[0x80];
    u8 grp_80[0xae4];
} Scene31;

typedef struct {
    s32 v[4];
} Date4;

extern void Gfx_SetMainBg0Offset(s32 x, s32 y);
extern void Gfx_SetMainBg1Offset(s32 x, s32 y);
extern void Gfx_SetSubBg0Offset(s32 x, s32 y);
extern void FileLoader_ReadSlice(const void *input, s32 offset, void *dest, u32 count);
extern void Calendar_LoadSignatureGraphic(CalendarObj *s);
void Calendar_RenderSprites(CalendarObj *s);
extern u32 data_020c9298;
extern u32 data_020c92b8;
extern u32 data_020c92dc;
extern u32 data_020c92fc;
extern u32 data_020c931c;
extern u16 data_020c6424[2];
extern u32 data_020c9338;
extern u32 data_020c9358;
extern u32 data_020c937c;
extern u32 data_020c939c;
extern u16 data_020c6420[2];
extern u32 data_020c93bc;
extern u32 data_020c93e0;
extern u32 data_020c9404;
extern u32 data_020c9424;
extern Date4 g_CurrentDate;

/* --- calendar_create.c --- */
Scene31 *Calendar_Create(Scene31 *s) {
    SpriteGroup_Construct(s->grp_80);
    return s;
}

/* --- calendar_update_init_destroy.c --- */
CalendarObj *Calendar_Destroy(CalendarObj *s) {
    SpriteGroup_UnloadSlot(&s->renderGroup, s->panelId, 0);
    SpriteGroup_Destroy(&s->renderGroup);
    return s;
}

void Calendar_Init(CalendarObj *s, s32 screen) {
    u16 pal0[2];
    u16 pal1[2];
    Date4 d;

    s->screen = screen;
    if (screen == 0) {
        s->panelId = 0;
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
    } else {
        s->panelId = 1;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
    }

    if (s->screen == 0) {
        u16 *scr;
        s32 y, x;
        FileLoader_LoadWithCallback(&data_020c9298, (void *)GX_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020c92b8, -1), (void *)GX_LoadOBJ, 0, 0x5000, 0);
        FileLoader_LoadWithCallback(&data_020c92dc, (void *)GX_LoadOBJPltt, 0, 0, 0);
        Gfx_SetMainBg0Offset(0, 0);
        FileLoader_LoadWithCallback(&data_020c92fc, (void *)GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(&data_020c931c, (void *)GX_LoadBGPltt, 0x1e0, 0x1e0, 0x20);
        MI_DmaFill32(GXi_DmaId, G2_GetBG1CharPtr(), 0, 0x8000);
        Gfx_SetMainBg1Offset(0x29, 0xd8);

        scr = (u16 *)AppHeap_AllocArray(0x800);
        for (y = 0; y < 0x20; y++) {
            for (x = 0; x < 0x20; x++) {
                scr[y * 0x20 + x] = (u16)((y * 0x20 + x) | 0xf000);
            }
        }
        DC_FlushRange(scr, 0x800);
        Gfx_LoadMainBg1Scr(scr, 0, 0x800);
        AppHeap_FreeArray(scr);

        pal0[0] = data_020c6424[0];
        pal0[1] = data_020c6424[1];
        GX_LoadBGPltt(pal0, 0, 4);
    } else {
        u16 *scr;
        s32 y, x;
        FileLoader_LoadWithCallback(&data_020c9338, (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020c9358, -1), (void *)GXS_LoadOBJ, 0, 0x5000, 0);
        FileLoader_LoadWithCallback(&data_020c937c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        Gfx_SetSubBg0Offset(0, 0);
        FileLoader_LoadWithCallback(&data_020c939c, (void *)GXS_LoadBGPltt, 0, 0, 0);
        MI_DmaFill32(GXi_DmaId, G2S_GetBG1CharPtr(), 0, 0x8000);
        Gfx_SetSubBg1Offset(0x29, 0xd8);

        scr = (u16 *)AppHeap_AllocArray(0x800);
        for (y = 0; y < 0x20; y++) {
            for (x = 0; x < 0x20; x++) {
                scr[y * 0x20 + x] = (u16)((y * 0x20 + x) | 0xf000);
            }
        }
        DC_FlushRange(scr, 0x800);
        Gfx_LoadSubBg1Scr(scr, 0, 0x800);
        AppHeap_FreeArray(scr);

        pal1[0] = data_020c6420[0];
        pal1[1] = data_020c6420[1];
        GXS_LoadBGPltt(pal1, 0, 4);
    }

    FileLoader_ReadSlice(&data_020c93bc, 0, s->pal40, 0x10);
    FileLoader_ReadSlice(&data_020c93e0, 0, s->pal60, 0x10);

    SpriteGroup_Init(&s->renderGroup);
    SpriteGroup_LoadSlot(&s->renderGroup, s->panelId, 0, &data_020c9404, &data_020c9424);

    Calendar_LoadSignatureGraphic(s);

    d = g_CurrentDate;
    s->todayYear = d.v[0];
    s->todayMonth = d.v[1];
    s->todayDay = d.v[2];
    s->todayDow = d.v[3];
    s->showStamps = 0;
}

void Calendar_UpdateAndRender(CalendarObj *s, s32 a1, s32 a2) {
    s->animTimer++;
    if (s->screen == 0) {
        GX_LoadOBJPltt((a2 != 0) ? (s->pal60 + 2) : (s->pal40 + 2), 0x1c2, 4);
        GX_LoadOBJPltt((a1 != 0) ? (s->pal60 + 6) : (s->pal40 + 6), 0x1c6, 4);
    } else {
        GXS_LoadOBJPltt((a2 != 0) ? (s->pal60 + 2) : (s->pal40 + 2), 0x1c2, 4);
        GXS_LoadOBJPltt((a1 != 0) ? (s->pal60 + 6) : (s->pal40 + 6), 0x1c6, 4);
    }
    Calendar_RenderSprites(s);
}

/* --- calendar_render_sprites.c --- */
typedef struct RenderGroup RenderGroup;

void Calendar_RenderSprites(CalendarObj *s)
{
    int v = (u32)s->viewYear % 100;

    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, v % 10 + 0x1f);
    s->renderX = s->headerY << 12;
    s->renderY = 0x82000;
    SpriteGroup_SubmitSprite(s->renderGroup);

    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, v / 10 + 0x1f);
    s->renderX = s->headerY << 12;
    s->renderY = 0x78000;
    SpriteGroup_SubmitSprite(s->renderGroup);

    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, s->viewMonth + 0x40);
    s->renderX = s->headerY << 12;
    s->renderY = 0x28000;
    SpriteGroup_SubmitSprite(s->renderGroup);

    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, 0x37);
    s->renderX = (s->headerY + 0x13) << 12;
    s->renderY = 0x18000;
    SpriteGroup_SubmitSprite(s->renderGroup);

    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, 0x38);
    s->renderX = (s->headerY + 0x13) << 12;
    s->renderY = 0xa8000;
    SpriteGroup_SubmitSprite(s->renderGroup);

    if (s->showStamps != 0) {
        int x;
        int y;
        int m;
        int n;
        CalendarObj *p;
        u32 i;
        int a;
        x = s->baseY + 0x10;
        n = s->firstDow;
        y = 0x11;
        for (a = 0; a < n; a++) {
            y += 0x1a;
        }
        i = 0;
        if (i < (u32)s->daysInMonth) {
            p = s;
            do {
                m = n % 7;
                if (p->days[0].hasStamp != 0) {
                    int px, py;
                    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, p->days[0].isBigStamp == 0 ? 0x33 : 0x39);
                    px = (x + p->days[0].stampDx) << 12;
                    py = (y + p->days[0].stampDy) << 12;
                    s->renderX = px;
                    s->renderY = py;
                    s->renderPalette = 9;
                    SpriteGroup_SubmitSprite(s->renderGroup);
                }
                if (m == 6) {
                    y = 0x11;
                    x -= 0x1a;
                } else {
                    y += 0x1a;
                }
                n++;
                p = (CalendarObj *)((u8 *)p + sizeof(CalendarDayInfo));
                i++;
            } while (i < (u32)s->daysInMonth);
        }
    }

    SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, 0x3a - s->weeks);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s->renderGroup);

    {
        int y;
        int m;
        int n;
        int x_fp;
        CalendarObj *p;
        u32 i;
        int x;
        int a;
        n = s->firstDow;
        x = s->baseY;
        y = 5;
        for (a = 0; a < n; a++) {
            y += 0x1a;
        }
        i = 0;
        if (i < (u32)s->daysInMonth) {
            p = s;
            x_fp = x << 12;
            do {
                m = n % 7;
                SpriteGroup_SelectSprite((RenderGroup *)s->renderGroup, s->panelId, 0, i);
                s->renderX = x_fp;
                s->renderY = y << 12;
                if (s->isCurrentMonth != 0 && (int)i == s->todayDay - 1) {
                    if ((s->animTimer & 0x3f) < 0x20) {
                        s->renderPalette = 3;
                    } else {
                        s->renderPalette = 4;
                    }
                } else if (m == 0) {
                    if (s->showStamps != 0 && p->days[0].hasStamp != 0) {
                        s->renderPalette = 0xc;
                    } else {
                        s->renderPalette = 2;
                    }
                } else if (m == 6) {
                    if (s->showStamps != 0 && p->days[0].hasStamp != 0) {
                        s->renderPalette = 0xa;
                    } else {
                        s->renderPalette = 1;
                    }
                } else {
                    if (s->showStamps != 0 && p->days[0].hasStamp != 0) {
                        s->renderPalette = 9;
                    }
                }
                SpriteGroup_SubmitSprite(s->renderGroup);
                if (m == 6) {
                    y = 5;
                    x_fp -= 0x1a000;
                } else {
                    y += 0x1a;
                }
                n++;
                p = (CalendarObj *)((u8 *)p + sizeof(CalendarDayInfo));
                i++;
            } while (i < (u32)s->daysInMonth);
        }
    }

    SpriteGroup_FlushPanel(s->renderGroup, s->panelId);
}

/* --- calendar_set_month.c --- */
typedef struct SaveEntry {
    u16 unk_00[9];
    u8 pad_12[2];
    u8 unk_14;
    u8 unk_15;
    u8 unk_16;
    u8 unk_17;
    s16 unk_18;
    s16 unk_1a;
    u8 pad_1c[4];
} SaveEntry;

typedef struct SlotHeader {
    u8 pad_00[4];
    u16 count;
} SlotHeader;

extern s32 Calendar_GetDaysInMonth(CalendarObj *self, s32 year, s32 month);
s32 Calendar_GetFirstDayOfWeek(void *self, s32 year, s32 month);
extern void Gfx_LoadMainBg0Scr(void);

extern const u8 data_020c91d8[];
extern const u8 data_020c91f8[];
extern const u8 data_020c9218[];
extern const u8 data_020c9238[];
extern const u8 data_020c9258[];
extern const u8 data_020c9278[];
extern SlotHeader **g_ProfileMetaSaves[];
extern SaveEntry g_SlotDayRecordHistory[];

s32 Calendar_SetMonth(CalendarObj *self, s32 year, s32 month, s32 day) {
    s32 a;
    s32 b;
    s32 i;
    SaveEntry *entry;
    s32 idx;
    s32 total;
    s32 y;
    s32 slot;
    s32 j;
    s32 count;

    self->viewYear = year - 2000;
    self->viewMonth = month;
    self->viewDay = day;
    if (self->viewYear == self->todayYear && month == self->todayMonth) {
        self->isCurrentMonth = 1;
    } else {
        self->isCurrentMonth = 0;
    }
    self->animTimer = 0;

    a = Calendar_GetDaysInMonth(self, year, month);
    b = Calendar_GetFirstDayOfWeek(self, year, month);
    self->daysInMonth = a;
    self->firstDow = b;
    self->weeks = ((a + b) % 7 != 0) ? 1 : 0;
    self->weeks += (a + b) / 7;

    if (self->weeks == 4) {
        FileLoader_LoadWithCallback(data_020c91d8, (void *)GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020c91f8, (void *)Gfx_LoadMainBg0Scr, 0, 0, 0);
        self->baseY = 0x68;
        self->headerY = 0xa7;
    } else if (self->weeks == 5) {
        FileLoader_LoadWithCallback(data_020c9218, (void *)GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020c9238, (void *)Gfx_LoadMainBg0Scr, 0, 0, 0);
        self->baseY = 0x76;
        self->headerY = 0xad;
    } else {
        FileLoader_LoadWithCallback(data_020c9258, (void *)GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020c9278, (void *)Gfx_LoadMainBg0Scr, 0, 0, 0);
        self->baseY = 0x82;
        self->headerY = 0xb4;
    }

    if (self->showStamps != 0) {
        slot = g_ActiveSaveSlot;
        y = year - 2000;
        for (i = 0; i < 31; i++) {
            self->days[i].hasStamp = 0;
            self->days[i].isBigStamp = 0;
            self->days[i].stampDx = 0;
            self->days[i].stampDy = 0;
        }
        entry = g_SlotDayRecordHistory;
        total = (*g_ProfileMetaSaves[slot])->count;
        for (i = 0; i < total; i++, entry++) {
            u32 d = entry->unk_16;
            s32 matched = 0;
            idx = d - 1;
            if (self->isCurrentMonth != 0) {
                if (entry->unk_17 != 0 && self->todayYear == entry->unk_14 && self->todayMonth == entry->unk_15 && (u32)self->todayDay >= d) {
                    self->days[idx].hasStamp = 1;
                    self->days[idx].stampDx = entry->unk_18;
                    self->days[idx].stampDy = entry->unk_1a;
                    matched = 1;
                }
            } else {
                if (entry->unk_17 != 0 && y == entry->unk_14 && month == entry->unk_15) {
                    self->days[idx].hasStamp = 1;
                    self->days[idx].stampDx = entry->unk_18;
                    self->days[idx].stampDy = entry->unk_1a;
                    matched = 1;
                }
            }
            if (matched != 0) {
                count = 0;
                for (j = 0; j < 9; j++) {
                    if (entry->unk_00[j] != 0) {
                        count++;
                    }
                }
                if (count >= 3) {
                    self->days[idx].isBigStamp = 1;
                }
            }
        }
    }

    return self->daysInMonth;
}
