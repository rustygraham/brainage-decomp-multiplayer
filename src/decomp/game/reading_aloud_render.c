#include "game/engine.h"
typedef unsigned char u8;
typedef int s32;

typedef struct {
    u8 pad0[0x258];
    s32 f258;
    s32 f25c;
    u8 pad1[0x24];
    s32 f284;
    u8 pad2[0x43c];
    s32 f6c4;
    u8 pad3[0x1b0];
    s32 f878;
    s32 f87c;
    s32 f880;
} UiObj;

#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    UI_FLAG_0 = 0,
    UI_FLAG_1 = 1
} UiFlag;
extern void ReadingAloud_UploadPagesToVram(UiObj *);
extern void SpriteGroup_SelectSprite(UiObj *, UiFlag, s32, s32);
extern void SpriteGroup_SubmitSprite(UiObj *);
extern void SpriteGroup_FlushPanel(UiObj *, s32);
void ReadingAloud_RenderSprites(UiObj *self);
#ifdef __cplusplus
}
#endif

void ReadingAloud_RenderSprites(UiObj *self) {
    UiFlag flag;

    ReadingAloud_UploadPagesToVram(self);
    flag = (g_IsLeftHanded != 0) ? UI_FLAG_0 : UI_FLAG_1;

    if (self->f878 == self->f87c) {
        SpriteGroup_SelectSprite(self, flag, 0, (self->f6c4 == 1) + 0x14);
        self->f258 = 0x100000;
        self->f25c = 0xc0000;
        self->f284 = 2;
        SpriteGroup_SubmitSprite(self);
    } else {
        SpriteGroup_SelectSprite(self, flag, 0, (self->f6c4 == 1) + 0x10);
        self->f258 = 0x100000;
        self->f25c = 0xc0000;
        self->f284 = 2;
        SpriteGroup_SubmitSprite(self);
    }

    if (self->f878 > 0 || self->f6c4 == 0) {
        SpriteGroup_SelectSprite(self, flag, 0, (self->f6c4 == 0) + 0x12);
        self->f258 = 0x100000;
        self->f25c = 0;
        self->f284 = 2;
        SpriteGroup_SubmitSprite(self);
    }

    if (self->f878 == self->f87c && self->f880 != 0) {
        SpriteGroup_SelectSprite(self, UI_FLAG_1, 0, 0x1a);
        self->f258 = 0x18000;
        self->f25c = 0x18000;
        self->f284 = 2;
        SpriteGroup_SubmitSprite(self);
    }

    SpriteGroup_FlushPanel(self, 0);
    SpriteGroup_FlushPanel(self, 1);
}
