#include "manager.h"
#include "portable_types.h"
extern void SpritePanel_InitOamManager(void *, PanelWord, PanelWord);
void SpritePanel_Init(void *context, PanelWord setting)
{
    PanelManager *manager = context;
    manager->setting = setting;
    SpritePanel_InitOamManager(context, (PanelWord)(uptr)context, setting);
    manager->enabled = 0;
}
