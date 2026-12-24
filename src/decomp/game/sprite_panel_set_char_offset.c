#include "manager.h"
void SpritePanel_SetSlotCharOffset(void *context, int slot, PanelWord value)
{
    PanelManager *manager = context;
    if (slot < 0)
        return;
    if (slot >= 8)
        return;
    if ((manager->enabled & (1u << slot)) != 0)
        manager->values[slot] = value;
}
