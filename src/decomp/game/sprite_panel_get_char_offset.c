#include "manager.h"
PanelWord SpritePanel_GetSlotCharOffset(void *context, int slot)
{
    PanelManager *manager = context;
    if (slot >= 0 && slot < 8) {
        if ((manager->enabled & (1u << slot)) != 0)
            return manager->values[slot];
    }
    return 0;
}
