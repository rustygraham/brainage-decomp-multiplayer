#include "app_state.h"
#include "game/engine.h"
extern void *NNS_G2dFindBinaryBlock(const void *, AppWord);
extern void DC_FlushRange(void *, AppWord);
extern void MI_DmaCopy16(AppWord, const void *, void *, AppWord);
extern void NNS_G2dUnpackNCER(void *);
void SpritePanel_UnpackNcer(void *unused, void *destination, const void *input, AppWord size)
{
    void *block;
    size = (size + 1u) & ~1u;
    block = NNS_G2dFindBinaryBlock(input, 0x4345424bu);
    if (block == 0)
        return;
    DC_FlushRange(destination, size);
    MI_DmaCopy16(GXi_DmaId, (unsigned char *)block + 8, destination, size);
    NNS_G2dUnpackNCER(destination);
}
