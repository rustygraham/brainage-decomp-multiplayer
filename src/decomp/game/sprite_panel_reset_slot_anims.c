#include "manager.h"
void SpritePanel_ResetSlotAnims(void *context, int slot)
{
    PanelManager *manager = context;
    int count;
    int index;
    if (slot < 0)
        return;
    if (slot >= 8)
        return;
    if ((manager->enabled & (1u << slot)) == 0)
        return;
    count = manager->banks[slot]->count;
    for (index = 0; index < count; ++index) {
        NNS_G2dInitCellAnimation(&manager->instances[slot][index],
            &manager->banks[slot]->records[index], manager->resources[slot]);
    }
}
