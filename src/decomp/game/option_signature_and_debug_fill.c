#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/save_system.h"
#include "game/profile_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    s32 v[12];
} DaysTbl;


extern s32 Image_Compress4bppTo1bpp(const void *input, void *output, s32 size, s32 maximum);
extern SignatureSave *SignatureSave_Create(SignatureSave *w);
extern s32 SignatureSave_Write(SignatureSave *w, s32 slot);
extern s32 ProfileHeaderSave_Write(ProfileHeaderSave *w, s32 slot);
extern SignatureSave *SignatureSave_Destroy(SignatureSave *w);
extern s32 JobWorker_PollBusy(void *worker);
extern s32 JobWorker_Enqueue(void *worker, void *a, s32 b, s32 c, void *d, s32 e, s32 f);
extern void *JobWorker_Destroy(void *worker);
extern void Gfx_SetMainBg3Offset(s32 x, s32 y);
extern void Gfx_SetSubBg2Offset(s32 x, s32 y);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern void JobWorker_Reset(void *worker);
extern void *JobWorker_Create(void *worker);
extern void *DocDialog_Create(void *dlg, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);

extern ProfileHeaderSave *g_ProfileHeaderSaves[];
extern SignatureSave *g_SignatureSaves[];
extern TouchState g_TouchState;
extern TouchState g_PrevTouchState;
extern u32 data_020cad48;
extern u32 data_020cad64;
extern u32 data_020cad88;
extern u32 data_020cadac;
extern u32 data_020cadcc;
extern u32 data_020cade8;
extern u32 data_020cae04;
extern u32 data_020cae20;
extern u32 data_020cae44;
extern u32 data_020cae68;
extern u32 data_020cae8c;
extern u32 data_020caed0;
extern u32 data_020caeb0;
extern u32 data_020caf0c;
extern u32 data_020caef0;
extern ProfileMetaSave *g_ProfileMetaSaves[];
extern DaysTbl data_020c64c8;

void OptionSignature_RenderFrame(OptionSignatureScene *s);
extern void OptionSignature_SaveSignature(OptionSignatureScene *s);

void DebugFillSave_InitScene(DebugFillSaveScene *s) {
    DaysTbl days;
    s32 idx;
    s32 m;
    s32 d;

    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffef;
    REG_DISPCNT_SUB &= 0xffcfffef;

    idx = 0;
    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;

    days = data_020c64c8;
    MI_CpuFill8(s->recs, 0, 0x3000);

    for (m = 0; m < 12; m++) {
        for (d = 0; d < days.v[m]; d++) {
            s->recs[idx].f00 = 0x600;
            s->recs[idx].f12 = 0x20;
            s->recs[idx].f14 = 5;
            s->recs[idx].f15 = (u8)(m + 1);
            s->recs[idx].f16 = (u8)(d + 1);
            s->recs[idx].f17 = 1;
            s->recs[idx].f18 = 0;
            s->recs[idx].f1a = 0;
            s->recs[idx].f1c = 0;
            s->recs[idx].f1d = 0;
            s->recs[idx].crc = SaveSystem_CalcChecksum(&s->recs[idx], 0x20);
            idx++;
            if (idx >= 360) {
                break;
            }
        }
        if (idx >= 360) {
            break;
        }
    }

    REG_DISPCNT &= ~0x1f00;
    REG_DISPCNT_SUB &= ~0x1f00;
}

void DebugFillSave_Update(DebugFillSaveScene *s) {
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
            case 0:
                break;
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        {
            u32 addr = (s->slot << 15) + 0x1b00;
            u8 *p = (u8 *)s->recs;
            s32 i;
            for (i = 0; i < 0x2d; i++, p += 0x100, addr += 0x100) {
                SaveSystem_WriteRaw(addr, p, 0x100);
                SaveSystem_WriteRaw(addr + 0x20000, p, 0x100);
            }
        }
        if (g_ProfileHeaderSaves[s->slot]->buf->isUsed != 1) {
            g_ProfileHeaderSaves[s->slot]->buf->birthYear = 0x7c6;
            g_ProfileHeaderSaves[s->slot]->buf->birthMonth = 1;
            g_ProfileHeaderSaves[s->slot]->buf->birthDay = 1;
            g_ProfileHeaderSaves[s->slot]->buf->f06 = 1;
            g_ProfileHeaderSaves[s->slot]->buf->isUsed = 1;
            g_ProfileHeaderSaves[s->slot]->buf->isLeftHanded = g_IsLeftHanded;
            g_ProfileHeaderSaves[s->slot]->buf->createdYear = 5;
            g_ProfileHeaderSaves[s->slot]->buf->createdMonth = 1;
            g_ProfileHeaderSaves[s->slot]->buf->createdDay = 1;
            ProfileHeaderSave_Write(g_ProfileHeaderSaves[s->slot], s->slot);
            MI_CpuCopy8(g_ProfileHeaderSaves[s->slot]->buf, g_ProfileHeaderSaves[s->slot]->buf, 0x10);
        }
        g_ProfileMetaSaves[s->slot]->buf->dayRecordCount = 0x168;
        g_ProfileMetaSaves[s->slot]->buf->playedGamesMask = 0xffff;
        g_ProfileMetaSaves[s->slot]->buf->unlockedTipsMask = 0x007fffff;
        g_ProfileMetaSaves[s->slot]->buf->stampDays = 0x168;
        g_ProfileMetaSaves[s->slot]->buf->unlockFlags = 0x7ff;
        g_ProfileMetaSaves[s->slot]->buf->lastBrainAge = 0x1f;
        g_ProfileMetaSaves[s->slot]->buf->lastBrainAgeYear = 5;
        g_ProfileMetaSaves[s->slot]->buf->lastBrainAgeMonth = 0xc;
        g_ProfileMetaSaves[s->slot]->buf->lastBrainAgeDay = 0x1a;
        SaveSystem_FlushSlotMeta(s->slot);
        s->field_6c8 = 3;
        s->state++;
        s->timer = -1;
        s->field_6bc = 0;
        s->field_6c0 = 0;
        break;
    case 2:
        if (s->timer > 15) {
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
            case 0:
                break;
            default:
                g_NextSceneId = s->field_6c8;
                break;
            }
        }
        break;
    }
    s->timer++;
}

OptionSignatureScene *OptionSignature_Create(OptionSignatureScene *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    {
        void *p = AppHeap_AllocObj(0x101b4);
        if (p != 0) {
            p = Canvas_Create(p);
        }
        s->field_6e4 = p;
    }
    {
        void *p = AppHeap_AllocObj(0xd8);
        if (p != 0) {
            p = JobWorker_Create(p);
        }
        s->field_6e8 = p;
    }
    {
        void *p = AppHeap_AllocObj(0x860);
        if (p != 0) {
            p = DocDialog_Create(p, g_AppMode, 0xcc, 0, 4, 1, 0, 1, 1);
        }
        s->field_6e0 = p;
    }
    s->field_6ec = AppHeap_AllocArray(0x6000);
    return s;
}

OptionSignatureScene *OptionSignature_Destroy(OptionSignatureScene *s) {
    {
        void *p = s->field_6e0;
        if (p != 0) {
            DocDialog_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    {
        void *p = s->field_6e4;
        if (p != 0) {
            Canvas_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    AppHeap_FreeArray(s->field_6ec);
    {
        void *p = s->field_6e8;
        if (p != 0) {
            if (p != 0) {
                JobWorker_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void OptionSignature_InitScene(OptionSignatureScene *s) {
    u16 *scr;
    s32 y, x;
    u16 c0;
    u16 c1;

    DocDialog_Init(s->field_6e0);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);
    REG_BG3CNT = (REG_BG3CNT & 0x43) | 0x1c00;

    MI_DmaFill32(GXi_DmaId, G2_GetBG3CharPtr(), 0, 0x8000);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG1CharPtr(), 0, 0x8000);
    MI_DmaFill32(GXi_DmaId, s->field_6ec, 0, 0x6000);

    Gfx_SetMainBg3Offset(0x6a, 0xdc);
    Gfx_SetSubBg2Offset(0, 0);

    scr = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            scr[y * 0x20 + x] = (u16)((y * 0x20 + x) | 0xf000);
        }
    }
    DC_FlushRange(scr, 0x800);
    Gfx_LoadMainBg3Scr(scr, 0, 0x800);
    Gfx_LoadSubBg1Scr(scr, 0, 0x800);
    AppHeap_FreeArray(scr);

    FileLoader_LoadWithCallback(&data_020cad48, (void *)GX_LoadBGPltt, 0x1e0, 0x1e0, 0x20);
    FileLoader_LoadWithCallback(&data_020cad64, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cad88, -1), (void *)GXS_LoadOBJ, 0, 0x3800, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cadac, -1), (void *)GXS_LoadOBJ, 0x1000, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020cadcc, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cade8, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    FileLoader_LoadWithCallback(&data_020cae04, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cae20, (void *)GXS_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cae44, (void *)Gfx_LoadSubBg2Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cae68, -1), (void *)GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cae8c, -1), (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020caeb0, &data_020caed0);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020caef0, &data_020caf0c);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    Canvas_Init(s->field_6e4, 2, 1, 0);
    Canvas_AddDrawRect(s->field_6e4, 0x68, 8, 0x40, 0xb0);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0x68, 8, 0x40, 0xb0);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x18, 0x60, 0x18, 0x60);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AttachCanvas(s->btnMgr, s->field_6e4);

    JobWorker_Reset(s->field_6e8);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->slot = g_ActiveSaveSlot;
    s->field_6d0 = 0;
    s->field_6d4 = 0;
    s->field_6d8 = 0;
    s->field_6dc = 0;

    if (g_ProfileSlotExists[s->slot] != 0) {
        const void *src = g_SignatureSaves[s->slot]->buf;
        Image_Decompress1bppTo4bpp(src, Canvas_GetPixelBuffer(s->field_6e4), 0x6000);
        JobWorker_Enqueue(s->field_6e8, Canvas_GetPixelBuffer(s->field_6e4), 0x100, 0xc0, s->field_6ec, 0xa0, 0x78);
    }

    c0 = 0x7fff;
    c1 = 0;
    GXS_LoadBGPltt(&c0, 0, 2);
    GXS_LoadBGPltt(&c1, 0x1e2, 2);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
}

void OptionSignature_Update(OptionSignatureScene *s) {
    s32 touch;

    touch = TouchBtnMgr_Update(s->btnMgr);
    OptionSignature_RenderFrame(s);
    DocDialog_Update(s->field_6e0);

    if (s->field_6e8 != 0) {
        Canvas_Update(s->field_6e4);
        JobWorker_PollBusy(s->field_6e8);
        if (g_TouchState.touch == 0 && g_PrevTouchState.touch != 0) {
            JobWorker_Enqueue(s->field_6e8, Canvas_GetPixelBuffer(s->field_6e4), 0x100, 0xc0, s->field_6ec, 0xa0, 0x78);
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
            case 0:
                break;
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsHeld(s->btnMgr) != 0 && touch == 0) {
            s->field_6d4 = 1;
            TouchBtnMgr_AddButton(s->btnMgr, 3, 0, 0xe0, 0x80, 0x20, 0x40);
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->field_6c4 = touch;
            s->field_6d0 = 1;
            if (touch == 1) {
                s->state = 4;
                Canvas_Clear(s->field_6e4, 0);
                s->field_6d4 = 0;
                TouchBtnMgr_RemoveButton(s->btnMgr, 3);
                Audio_PlaySeq(0x16);
            } else if (touch == 2) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                s->field_6dc = 1;
                Audio_PlaySfx(0);
            } else if (touch == 3) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                s->field_6d8 = 1;
                Audio_PlaySeq(0x11);
            }
        }
        break;
    case 2:
        if (s->field_6d8 != 0) {
            OptionSignature_SaveSignature(s);
            s->field_6d8 = 0;
        }
        {
            s32 prev = s->field_6d0;
            s->field_6d0 = (touch != -1) ? 1 : 0;
            if (prev != s->field_6d0) {
                SpriteGroup_ResetSlotAnims(s, 1, 0);
            }
        }
        if (s->timer > 15) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            void *p = s->field_6e8;
            if (p != 0) {
                JobWorker_Destroy(p);
                AppHeap_FreeObj(p);
            }
            s->field_6e8 = 0;
            if (s->field_6dc != 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 4;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                if (g_FadeMode == 0) {
                    g_FadeMode = 3;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                g_NextSceneId = SCENE_OPTION_MENU;
                break;
            }
        }
        break;
    case 4:
        {
            s32 prev = s->field_6d0;
            s->field_6d0 = (touch != -1) ? 1 : 0;
            if (prev != s->field_6d0) {
                s->state = 1;
                s->field_6c4 = touch;
            }
        }
        break;
    }

    s->timer++;
    if (s->field_6e8 != 0) {
        MI_DmaCopy32(GXi_DmaId, s->field_6ec, G2_GetBG3CharPtr(), 0x6000);
        MI_DmaCopy32(GXi_DmaId, Canvas_GetPixelBuffer(s->field_6e4), G2S_GetBG1CharPtr(), 0x6000);
    }
}

void OptionSignature_RenderFrame(OptionSignatureScene *s) {
    SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c4 == 2) ? 1 : 0);
    s->renderX = 0x100000;
    s->renderY = 0;
    SpriteGroup_SubmitSprite(s);

    if (s->field_6d4 != 0) {
        SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c4 == 3) ? 3 : 2);
    } else {
        SpriteGroup_SelectSprite(s, 1, 1, 0xa);
    }
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->field_6c4 == 1) ? 0x11 : 0x10);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 0xf);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}
