#include "app_state.h"
extern void Canvas_Clear(void *, void *);
extern void Canvas_ClearTouchButtons(void *);
void Canvas_Init(void *context, AppInt brush_size, AppWord color, void *destination)
{
    AppState *state = context;
    state->base_count = 0;
    state->previous_y = -1;
    state->previous_x = state->previous_y;
    state->pending = 0;
    state->setting = 1;
    state->unknown_0009c = 0;
    if (brush_size > 0)
        state->brush_size = brush_size;
    state->color = (AppByte)color;
    Canvas_Clear(context, destination);
    Canvas_ClearTouchButtons(context);
    state->opaque_101b0 = 0;
}
