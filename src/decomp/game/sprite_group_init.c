#include "render_view.h"
#include "game/engine.h"
extern void NNS_G2dInitOamManagerModule(void);
extern void SpritePanel_Init(void *, PanelWord);
void SpriteGroup_Init(RenderGroup *group)
{
    NNS_G2dInitOamManagerModule();
    SpritePanel_Init(&group->panels[0], 0);
    SpritePanel_Init(&group->panels[1], 1);
    SpritePanel_Init(&group->panels[2], 2);
    group->mirror = g_IsLeftHanded;
}
