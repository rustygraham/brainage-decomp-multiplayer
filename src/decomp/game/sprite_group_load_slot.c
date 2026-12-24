#include "render_view.h"
extern void SpritePanel_LoadSlot(void *, int, const signed char *, const signed char *);
extern void SpritePanel_SetSlotCharOffset(void *, int, PanelWord);
void SpriteGroup_LoadSlot(RenderGroup *group, int panel, int slot, const signed char *first, const signed char *second)
{
    switch (panel) {
    case 0:
        SpritePanel_LoadSlot(&group->panels[0], slot, first, second);
        SpritePanel_SetSlotCharOffset(&group->panels[0], slot, 0);
        break;
    case 1:
        SpritePanel_LoadSlot(&group->panels[1], slot, first, second);
        SpritePanel_SetSlotCharOffset(&group->panels[1], slot, 0);
        break;
    case 2:
        SpritePanel_LoadSlot(&group->panels[2], slot, first, second);
        SpritePanel_SetSlotCharOffset(&group->panels[2], slot, 0);
        break;
    }
}
