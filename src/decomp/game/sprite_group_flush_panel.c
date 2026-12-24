#include "manager.h"
extern void SpritePanel_FlushOam(void *);
void SpriteGroup_FlushPanel(void *object, int selection)
{
    PanelManager *panels = object;
    switch (selection) {
    case 0:
        SpritePanel_FlushOam(&panels[0]);
        return;
    case 1:
        SpritePanel_FlushOam(&panels[1]);
        return;
    case 2:
        SpritePanel_FlushOam(&panels[2]);
        return;
    default:
        return;
    }
}
