#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
} Obj3CFC0;


void DrawingGallery_RenderFourPlayers(Obj3CFC0 *s) {
    SpriteGroup_SelectSprite(s, 0, 0, 8);
    s->pos_x = 0x90000;
    s->pos_y = 0x30000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 0, 0, 11);
    s->pos_x = 0x50000;
    s->pos_y = 0x30000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 0, 0, 9);
    s->pos_x = 0x90000;
    s->pos_y = 0x90000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 0, 0, 12);
    s->pos_x = 0x50000;
    s->pos_y = 0x90000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 8);
    s->pos_x = 0x90000;
    s->pos_y = 0x30000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 11);
    s->pos_x = 0x50000;
    s->pos_y = 0x30000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 9);
    s->pos_x = 0x90000;
    s->pos_y = 0x90000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 12);
    s->pos_x = 0x50000;
    s->pos_y = 0x90000;
    SpriteGroup_SubmitSprite(s);
}
