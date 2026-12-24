#include "app_state.h"
extern void TouchBtnMgr_SyncCanvasRegions(AppWord);
void Canvas_AddDrawRect(void *context, AppInt x, AppInt y, AppInt width, AppInt height)
{
    AppState *state = context;
    if (state->base_count < 8) {
        state->base_x[state->base_count] = x;
        state->base_y[state->base_count] = y;
        state->base_width[state->base_count] = width;
        state->base_height[state->base_count] = height;
        ++state->base_count;
        if (state->opaque_101b0 != 0)
            TouchBtnMgr_SyncCanvasRegions(state->opaque_101b0);
    }
}
