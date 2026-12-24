#include "app_state.h"
void Canvas_ClearTouchButtons(void *context)
{
    AppState *state = context;
    AppInt index;
    state->count = 0;
    for (index = 0; index < 12; ++index) {
        state->flags[index] = 0;
        state->counters[index] = 0;
    }
}
