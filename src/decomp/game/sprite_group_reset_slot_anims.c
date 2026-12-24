#include "render_view.h"
extern void SpritePanel_ResetSlotAnims(void *, int slot);
void SpriteGroup_ResetSlotAnims(RenderGroup *group, int panel, int slot)
{
    switch (panel) {
    case 0: SpritePanel_ResetSlotAnims(&group->panels[0], slot); break;
    case 1: SpritePanel_ResetSlotAnims(&group->panels[1], slot); break;
    case 2: SpritePanel_ResetSlotAnims(&group->panels[2], slot); break;
    }
}
