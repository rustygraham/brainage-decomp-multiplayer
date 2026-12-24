#include "app_state.h"
#include "game/engine.h"
extern void DC_FlushRange(void *, AppWord);
extern void MI_DmaFill32(AppWord, const void *, void *, AppWord);
void Canvas_Clear(void *context, void *destination)
{
    AppState *state = context;
    DC_FlushRange(state->storage_000a0, 0x10000);
    MI_DmaFill32(GXi_DmaId, state->storage_000a0, destination, 0x10000);
    state->unknown_0009c = 0;
}
