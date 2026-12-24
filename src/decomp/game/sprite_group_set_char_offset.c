#include "render_view.h"
extern void SpritePanel_SetSlotCharOffset(void *, int slot, PanelWord value);
void SpriteGroup_SetSlotCharOffset(RenderGroup *group, int panel, int slot, PanelWord value)
{
    switch (panel) {
    case 0: SpritePanel_SetSlotCharOffset(&group->panels[0], slot, value); break;
    case 1: SpritePanel_SetSlotCharOffset(&group->panels[1], slot, value); break;
    case 2: SpritePanel_SetSlotCharOffset(&group->panels[2], slot, value); break;
    }
}
