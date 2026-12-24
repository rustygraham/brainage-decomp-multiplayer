#include "sdk/nnsys.h"
#include "game/drawing_quiz.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef int s32;


extern void DrawingGallery_RenderFourPlayers(DrawingGalleryScene *s);
extern void DrawingGallery_RenderThreePlayers(DrawingGalleryScene *s);
extern void DrawingGallery_RenderTwoPlayers(DrawingGalleryScene *s);

void DrawingGallery_RenderSprites(DrawingGalleryScene *s) {
    SpriteGroup_SelectSprite(s, 1, 0, (s->selBtn == 0) ? 0xe : 0xd);
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    if (s->layout == 2) {
        DrawingGallery_RenderTwoPlayers(s);
    } else if (s->layout == 3) {
        DrawingGallery_RenderThreePlayers(s);
    } else {
        DrawingGallery_RenderFourPlayers(s);
    }
    SpriteGroup_FlushPanel(s, 0);
    SpriteGroup_FlushPanel(s, 1);
}

void DrawingGallery_RenderTwoPlayers(DrawingGalleryScene *s) {
    SpriteGroup_SelectSprite(s, 0, 0, 7);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 0, 0, 0xa);
    s->renderX = 0x1c000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 7);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 0xa);
    s->renderX = 0x1c000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);
}

void DrawingGallery_RenderThreePlayers(DrawingGalleryScene *s) {
    SpriteGroup_SelectSprite(s, 0, 0, 8);
    s->renderX = 0x90000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 0, 0, 0xb);
    s->renderX = 0x50000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 8);
    s->renderX = 0x90000;
    s->renderY = 0x30000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 0xb);
    s->renderX = 0x50000;
    s->renderY = 0x30000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 9);
    s->renderX = 0x90000;
    s->renderY = 0x90000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 0xc);
    s->renderX = 0x50000;
    s->renderY = 0x90000;
    SpriteGroup_SubmitSprite(s);
}
