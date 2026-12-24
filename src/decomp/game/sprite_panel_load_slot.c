#include "manager.h"
#include "game/engine.h"
extern void FileLoader_OpenAndReadAll(void *, const signed char *);
extern void FileLoader_CloseAndFree(void *);
extern void SpritePanel_UnpackNcer(void *, void *, const void *, PanelWord);
extern void SpritePanel_UnpackNanr(void *, void *, const void *, PanelWord);
typedef struct PanelLoadContext {
    PanelWord unknown[17];
    void *buffer;
    PanelWord size;
} PanelLoadContext;
#ifndef NON_MATCHING
typedef char PanelLoadContextSize[sizeof(PanelLoadContext)==76 ? 1 : -1];
#endif
void SpritePanel_LoadSlot(void *context, int slot, const signed char *first_input, const signed char *second_input)
{
    PanelManager *manager = context;
    PanelLoadContext loaded;
    PanelHalf index;
    PanelWord count;
    PanelWord mask;
    if (slot < 0)
        return;
    if (slot >= 8)
        return;
    mask = 1u << slot;
    if ((manager->enabled & mask) != 0)
        return;
    FileLoader_OpenAndReadAll(&loaded, first_input);
    manager->resources[slot] = AppHeap_AllocArray(loaded.size);
    SpritePanel_UnpackNcer(context, manager->resources[slot], loaded.buffer, loaded.size);
    FileLoader_CloseAndFree(&loaded);
    FileLoader_OpenAndReadAll(&loaded, second_input);
    manager->banks[slot] = AppHeap_AllocArray(loaded.size);
    SpritePanel_UnpackNanr(context, manager->banks[slot], loaded.buffer, loaded.size);
    FileLoader_CloseAndFree(&loaded);
    count = manager->banks[slot]->count;
    manager->instances[slot] = AppHeap_AllocArray(count * sizeof(PanelInstance));
    for (index = 0; index < count; ++index) {
        NNS_G2dInitCellAnimation(&manager->instances[slot][index], &manager->banks[slot]->records[index], manager->resources[slot]);
    }
    manager->counts[slot] = count;
    manager->enabled |= mask;
}
