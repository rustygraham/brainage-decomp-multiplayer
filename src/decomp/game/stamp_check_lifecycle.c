#include "game/ui_framework.h"
typedef unsigned char u8;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 cal_290[0x488];
    u8 btn_718[4];
} Scene31EBC;

extern int Calendar_Destroy(void *cal);
extern int Calendar_Create(void *cal);

Scene31EBC *StampCheck_Create(Scene31EBC *s) {
    SpriteGroup_Construct(s);
    Calendar_Create(s->cal_290);
    TouchBtnMgr_Construct(s->btn_718);
    return s;
}

Scene31EBC *StampCheck_Destroy(Scene31EBC *s) {
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(s->btn_718);
    Calendar_Destroy(s->cal_290);
    SpriteGroup_Destroy(s);
    return s;
}
