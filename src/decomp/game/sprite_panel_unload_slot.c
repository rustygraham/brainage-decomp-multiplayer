#include "manager.h"
#include "game/engine.h"
void SpritePanel_UnloadSlot(void *context, int slot)
{
    PanelManager *manager = context;
    PanelWord mask;
    if (slot < 0)
        return;
    if (slot >= 8)
        return;
    mask = 1u << slot;
    if ((manager->enabled & mask) == 0)
        return;
    AppHeap_FreeArray(manager->resources[slot]);
    manager->resources[slot] = 0;
    AppHeap_FreeArray(manager->banks[slot]);
    manager->banks[slot] = 0;
    AppHeap_FreeArray(manager->instances[slot]);
    manager->instances[slot] = 0;
    manager->enabled &= ~mask;
}
