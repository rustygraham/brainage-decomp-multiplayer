#include "render_view.h"
extern void SpritePanel_ResetAnim(void *, int slot, int index);
void SpriteGroup_ResetAnim(RenderGroup *group, int panel, int slot, int index)
{
    switch (panel) {
    case 0: SpritePanel_ResetAnim(&group->panels[0], slot, index); break;
    case 1: SpritePanel_ResetAnim(&group->panels[1], slot, index); break;
    case 2: SpritePanel_ResetAnim(&group->panels[2], slot, index); break;
    }
}
