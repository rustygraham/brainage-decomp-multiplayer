#include "game/minigame_scenes.h"
#include "game/ui_framework.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;

enum {
    SCR_0 = 0,
    SCR_1 = 1
};


extern int Locale_GetLanguage(int arg);

extern const u8 data_020c75b0[];
extern const s32 data_020c75bc[];
extern const s32 data_020c75cc[];

void Stroop_RenderSprites(StroopScene *s) {
    SpriteGroup_SelectSprite(s, 1, 0, s->cancelFlag == 0 ? 0x1f : 0x1e);
    s->renderX = 0x100000;
    s->renderY = 0;
    SpriteGroup_SubmitSprite(s);

    switch (s->mode) {
    case 0: {
        s32 i;
        for (i = 0; i < 5; i++) {
            if (s->questions[i].color != -1) {
                s32 panel = (i % 2 == 0) ? SCR_0 : SCR_1;
                s32 idx = data_020c75bc[s->questions[i].word];
                s32 pal = data_020c75b0[s->questions[i].color];
                if (i == s->curIdx && s->feedback < 0) {
                    SpriteGroup_SelectSprite(s, panel, 0, 0x1c);
                    s->renderX = data_020c75cc[i];
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                }
                SpriteGroup_SelectSprite(s, panel, 0, idx);
                s->renderX = data_020c75cc[i] - s->scroll;
                s->renderY = 0x60000;
                s->renderPal = pal;
                SpriteGroup_SubmitSprite(s);
            }
        }
        break;
    }
    case 1: {
        s32 x = (0xc0 - (s->curPos / 2) * 0x40) << 12;
        if (s->solvedCount != s->totalQuestions) {
            if (s->milestone != 0 && s->milestone != -1) {
                s32 x2 = (0xc0 - (s->milestonePos / 2) * 0x40) << 12;
                s32 panel = (s->milestonePos % 2 == 0) ? SCR_0 : SCR_1;
                s32 idx = s->solvedCount / 10 - 1;
                idx += Locale_GetLanguage(-1) * 4;
                SpriteGroup_SelectSprite(s, panel, 0, idx);
                s->renderX = x2;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
            }
            if (s->questions[0].color != -1) {
                s32 panel = (s->curPos % 2 == 0) ? SCR_0 : SCR_1;
                s32 idx = data_020c75bc[s->questions[0].word];
                s32 pal = data_020c75b0[s->questions[0].color];
                if (s->feedback < 0) {
                    SpriteGroup_SelectSprite(s, panel, 0, 0x1c);
                    s->renderX = x;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                }
                SpriteGroup_SelectSprite(s, panel, 0, idx);
                s->renderX = x;
                s->renderY = 0x60000;
                s->renderPal = pal;
                SpriteGroup_SubmitSprite(s);
            }
        }
        if (s->feedback > 0) {
            SpriteGroup_SelectSprite(s, (s->okPos % 2 == 0) ? SCR_0 : SCR_1, 0, 0x1d);
            s->renderX = s->okX;
            s->renderY = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
        break;
    }
    }

    SpriteGroup_FlushPanel(s, 0);
    SpriteGroup_FlushPanel(s, 1);
}

#ifdef __cplusplus
}
#endif
