#include "game/flash_memory.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    s32 a[5][2];
} PosTbl74350;

typedef struct {
    s32 x;
    s32 y;
} Coord73;

extern const PosTbl74350 data_020c76a0;
extern const u8 data_020c76c8[][16];
extern const s8 data_020d07e0[];
extern s32 g_FlashMemoryLastScore;

extern s32 Locale_GetLanguage(s32 arg);
extern void TextMgr_SetStringTag(void *m, s32 idx, const void *str);
extern void TouchBtnMgr_SetPos(void *m, s32 id, s32 x, s32 y);

void FlashMemory_RenderBoard(FlashMemoryGame *s);
void FlashMemory_GenerateBoard(FlashMemoryGame *s);

void FlashMemory_Update(FlashMemoryGame *s) {
    PosTbl74350 pos = data_020c76a0;
    s32 lang;

    lang = Locale_GetLanguage(-1);
    FlashMemory_RenderBoard(s);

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
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        {
            s32 cd;
            s32 snd = -1;
            if (s->field_7d8 == 0) {
                cd = 3 - s->timer / 60;
                if (s->timer % 60 == 0) {
                    snd = cd;
                }
            } else {
                cd = 3 - s->timer / 40;
                if (s->timer % 40 == 0) {
                    snd = cd;
                }
            }
            switch (snd) {
            case 1:
                Audio_PlaySfx(0x26);
                break;
            case 2:
                Audio_PlaySfx(0x25);
                break;
            case 3:
                Audio_PlaySfx(0x24);
                break;
            }
            if (s->timer == 0) {
                TextMgr_ClearWindow(s->textMgr, 1, 1);
                TextMgr_SetStringTag(s->textMgr, 0, data_020d07e0);
                TextMgr_DrawMessageById(s->textMgr, 1, 0x21, 0xe0, 0xf, 0, 1, 1, 0x60, 0x80);
            }
            SpriteGroup_SelectSprite(s, 0, 0, 0xb);
            s->renderX = pos.a[lang][0];
            s->renderY = pos.a[lang][1];
            SpriteGroup_SubmitSprite(s);
            if (cd > 0) {
                SpriteGroup_SelectSprite(s, 0, 0, cd);
                s->renderX = 0xe0000;
                s->renderY = 0xa4000;
                SpriteGroup_SubmitSprite(s);
            } else {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
        }
        break;
    case 2:
        s->showNumbers = 1;
        SpriteGroup_SelectSprite(s, 0, 0, 0xb);
        s->renderX = pos.a[lang][0];
        s->renderY = pos.a[lang][1];
        SpriteGroup_SubmitSprite(s);
        if (s->revealTimer <= s->timer) {
            s->showNumbers = 0;
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer >= 0x1e) {
            s->flag_7fc = 1;
            TextMgr_ClearWindow(s->textMgr, 1, 1);
            TextMgr_DrawMessageById(s->textMgr, 1, 0x22, 0xde, 8, 0, 1, 1, 0x60, 0x80);
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        } else {
            SpriteGroup_SelectSprite(s, 0, 0, 0xb);
            s->renderX = pos.a[lang][0];
            s->renderY = pos.a[lang][1];
            SpriteGroup_SubmitSprite(s);
        }
        break;
    case 4:
        {
            s32 btn = TouchBtnMgr_Update(s->btnMgr);
            if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
                if (btn == s->curIdx) {
                    s->curIdx++;
                    if (s->count <= s->curIdx) {
                        s->field_7e4++;
                        s->level = Math_MinInt(s->level + 1, 9);
                        s->field_7f0 += s->count;
                        if (s->score < s->count) {
                            s->score = s->count;
                        }
                        s->state++;
                        s->timer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        s->mark = 0x1e;
                        Audio_PlaySfx(0x29);
                    } else {
                        Audio_PlaySeq(0x12);
                    }
                } else if (s->curIdx < btn) {
                    Audio_PlaySeq(0x13);
                    s->curIdx = s->count;
                    s->level = Math_MaxInt(s->level - 1, 0);
                    s->mark = -0x1e;
                    s->state++;
                    s->timer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                }
            }
        }
        break;
    case 5:
        if (s->timer >= 0x1e) {
            s->flag_7fc = 0;
            s->field_7d8++;
            if (s->field_7d8 < 10) {
                FlashMemory_GenerateBoard(s);
                s->state = 1;
                s->timer = -1;
            } else {
                g_LastResultScore = Math_MinInt(s->field_7e4, 0xffff);
                g_FlashMemoryLastScore = Math_MinInt(s->score, 0xffff);
                g_LastResultCount = Math_MinInt(s->field_7f0, 0xffff);
                s->field_6c8 = 0x2b;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
        }
        break;
    case 6:
        if (s->timer == 0x1e) {
            Audio_PlaySeq(8);
        } else if (s->timer >= 0x8c) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
            s->state = -1;
            s->timer = -1;
        }
        break;
    case -1:
        switch (g_FadeMode == 0) {
        default:
            g_NextSceneId = s->field_6c8;
            break;
        case 0:
            break;
        }
        break;
    }

    if (s->state >= 1 && s->state <= 5 && (g_PadTriggered & 8) != 0) {
        s->field_6c8 = 0x32;
        if (g_FadeMode == 0) {
            g_FadeMode = 3;
            g_FadeDirection = 0;
            g_FadeScreenMask = 3;
            g_FadeDuration = 0x10;
            g_FadeTimer = 0;
        }
        s->state = -1;
        s->timer = -1;
    }

    s->mark = Math_Approach(s->mark, 0, 1);
    s->timer++;
}

void FlashMemory_RenderBoard(FlashMemoryGame *s) {
    if (s->mark != 0) {
        SpriteGroup_SelectSprite(s, 0, 0, ((s->mark > 0) ? 0 : 1) + 0xc);
        s->renderX = 0x76000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }
    if (s->field_7d8 < 10) {
        s32 x, y;
        s32 r, c;
        for (r = 0; r < 4; r++) {
            for (c = 0; c < 4; c++) {
                s32 idx = r * 4 + c;
                if (s->cells[idx].id != -1) {
                    x = s->cells[idx].x;
                    y = s->cells[idx].y;
                    if (s->showNumbers != 0) {
                        if (s->cells[idx].num < 10) {
                            SpriteGroup_SelectSprite(s, 0, 0, s->cells[idx].num);
                            s->renderX = x;
                            s->renderY = y;
                            SpriteGroup_SubmitSprite(s);
                        } else {
                            SpriteGroup_SelectSprite(s, 0, 0, s->cells[idx].num % 10);
                            s->renderX = x;
                            s->renderY = y + 0xa000;
                            SpriteGroup_SubmitSprite(s);
                            SpriteGroup_SelectSprite(s, 0, 0, s->cells[idx].num / 10);
                            s->renderX = x;
                            s->renderY = y - 0xa000;
                            SpriteGroup_SubmitSprite(s);
                        }
                    } else {
                        SpriteGroup_SelectSprite(s, 0, 0, 10);
                        s->renderX = x;
                        s->renderY = y;
                        SpriteGroup_SubmitSprite(s);
                    }
                    if (s->flag_7fc != 0) {
                        if (s->showNumbers == 0 && s->cells[idx].id < s->curIdx) {
                            if (s->cells[idx].num < 10) {
                                SpriteGroup_SelectSprite(s, 1, 0, s->cells[idx].num);
                                s->renderX = x;
                                s->renderY = y;
                                SpriteGroup_SubmitSprite(s);
                            } else {
                                SpriteGroup_SelectSprite(s, 1, 0, s->cells[idx].num % 10);
                                s->renderX = x;
                                s->renderY = y + 0xa000;
                                SpriteGroup_SubmitSprite(s);
                                SpriteGroup_SelectSprite(s, 1, 0, s->cells[idx].num / 10);
                                s->renderX = x;
                                s->renderY = y - 0xa000;
                                SpriteGroup_SubmitSprite(s);
                            }
                        } else {
                            SpriteGroup_SelectSprite(s, 1, 0, 10);
                            s->renderX = x;
                            s->renderY = y;
                            SpriteGroup_SubmitSprite(s);
                        }
                    }
                }
            }
        }
    }
    SpriteGroup_FlushPanel(s, 0);
    SpriteGroup_FlushPanel(s, 1);
}

void FlashMemory_GenerateBoard(FlashMemoryGame *s) {
    Coord73 coords[16];
    s32 used[16];
    s32 total = 0;
    s32 i;
    s32 maxX;
    s32 maxY;
    s32 x, y;
    s32 startX, startY;

    s->curIdx = 0;
    s->showNumbers = 0;
    for (i = 0; i < 16; i++) {
        used[i] = 0;
        coords[i].x = -1;
        coords[i].y = -1;
        s->cells[i].id = -1;
        s->cells[i].num = -1;
        TouchBtnMgr_SetPos(s->btnMgr, i, 300, 300);
        if (data_020c76c8[s->level][i] == 1) {
            total++;
        }
    }

    maxX = 0;
    maxY = 0;
    s->count = 0;
    s->revealTimer = (s->level + 1) * 8 + 30;

    for (x = 0; x < 4; x++) {
        for (y = 0; y < 4; y++) {
            s32 idx = x * 4 + y;
            if (data_020c76c8[s->level][idx] == 1) {
                s32 r;
                do {
                    r = Rng_Next((total < 10) ? 10 : total);
                } while (used[r] != 0);
                s->cells[idx].num = r + 1;
                used[r] = 1;
                if (maxY < y) {
                    maxY = y;
                }
                coords[r].x = x;
                coords[r].y = y;
                s->count++;
                if (maxX < x) {
                    maxX = x;
                }
            }
        }
    }

    if (s->count < 12) {
        startX = 143 - ((maxX + 1) * 50) / 2;
    } else {
        startX = 121 - ((maxX + 1) * 50) / 2;
    }
    startY = 121 - ((maxY + 1) * 50) / 2;

    {
        s32 j;
        s32 btn;
        for (j = 0, btn = 0; j < 16; j++) {
            if (coords[j].x != -1) {
                s32 px = startX + coords[j].x * 50;
                s32 py = startY + coords[j].y * 50;
                s32 idx;
                TouchBtnMgr_SetPos(s->btnMgr, btn, px, py);
                idx = coords[j].x * 4 + coords[j].y;
                s->cells[idx].id = btn;
                s->cells[idx].x = px << 12;
                s->cells[idx].y = py << 12;
                btn++;
            }
        }
    }
}
