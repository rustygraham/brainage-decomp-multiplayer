#include "manager.h"
void SpritePanel_FlushOam(void *context)
{
    NNS_G2dApplyOamManagerToHW(context);
    NNS_G2dResetOamManagerBuffer(context);
}
