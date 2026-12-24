#include "manager.h"
void SpritePanel_ResetAnim(void *context, int slot, int index)
{
    PanelManager *manager = context;
    PanelBank *bank;
    int count;
    if (slot < 0)
        return;
    if (slot >= 8)
        return;
    if ((manager->enabled & (1u << slot)) == 0)
        return;
    bank = manager->banks[slot];
    count = bank->count;
    if (index < 0)
        return;
    if (index >= count)
        return;
    NNS_G2dInitCellAnimation(&manager->instances[slot][index], &bank->records[index], manager->resources[slot]);
}
