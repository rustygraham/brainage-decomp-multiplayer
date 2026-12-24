#include "render_view.h"
extern void SpritePanel_UnloadSlot(void *, int slot);
void SpriteGroup_UnloadSlot(RenderGroup *group, int panel, int slot)
{
    switch (panel) {
    case 0: SpritePanel_UnloadSlot(&group->panels[0], slot); break;
    case 1: SpritePanel_UnloadSlot(&group->panels[1], slot); break;
    case 2: SpritePanel_UnloadSlot(&group->panels[2], slot); break;
    }
}
