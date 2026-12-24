#include "app_state.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
typedef struct AppLocalDescriptor AppLocalDescriptor;
typedef void (*AppDescriptorOperation)(AppLocalDescriptor *, AppWord, AppInt, AppInt, AppWord, AppWord);
struct AppLocalDescriptor {
    AppWord unknown[7];
    AppDescriptorOperation operation;
};
extern void DC_FlushRange(void *, AppWord);
void Canvas_ClearRect(void *context, AppWord argument, AppInt first, AppInt second, AppWord extra_first, AppWord extra_second)
{
    AppState *state = context;
    AppLocalDescriptor descriptor;
    DC_FlushRange(state->storage_000a0, 0x10000);
    NNS_G2dCharCanvasInitForBG(&descriptor, state->storage_000a0, 32, 32, 4);
    second = Math_MaxInt(second, 0);
    first = Math_MaxInt(first, 0);
    descriptor.operation(&descriptor, argument, first, second, extra_first, extra_second);
    state->unknown_0009c = 0;
}
