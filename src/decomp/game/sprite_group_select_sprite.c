#include "render_view.h"
extern PanelWord SpritePanel_GetSlotCharOffset(void *, int);
static inline PanelInstance *lookup(PanelManager *manager, int slot, int index)
{
    if (slot >= 0 && slot < 8 && (manager->enabled & (1u << slot))) {
        if (index < (int)manager->counts[slot])
            return &manager->instances[slot][index];
    }
    return 0;
}
void SpriteGroup_SelectSprite(RenderGroup *group, int panel, int slot, int index)
{
    PanelWord value = 0;
    group->render.unknown_08 = slot;
    switch (panel) {
    case 0:
        group->render.instance = lookup(&group->panels[0], slot, index);
        group->render.owner = &group->panels[0];
        value = SpritePanel_GetSlotCharOffset(&group->panels[0], slot);
        break;
    case 1:
        group->render.instance = lookup(&group->panels[1], slot, index);
        group->render.owner = &group->panels[1];
        value = SpritePanel_GetSlotCharOffset(&group->panels[1], slot);
        break;
    case 2:
        group->render.instance = lookup(&group->panels[2], slot, index);
        group->render.owner = &group->panels[2];
        value = SpritePanel_GetSlotCharOffset(&group->panels[2], slot);
        break;
    }
    group->render.unknown_2c = value;
    group->render.position.x = 0;
    group->render.position.y = 0;
    group->render.scale_x = 0x1000;
    group->render.scale_y = 0x1000;
    group->render.angle = 0;
    group->render.force_transform = 0;
    group->render.option_24 = 0;
    group->render.matrix_index = 0xffff;
    group->render.field12_add = 0;
    group->render.field12_override = -1;
    group->render.unknown_1c = 0;
    group->render.index_add = group->render.unknown_2c;
    group->render.field10_add = 0;
}
