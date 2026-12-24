#include "app_state.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
extern AppInt Canvas_DrawLine(void *, AppInt, AppInt, AppInt, AppInt);
extern void Canvas_UpdateTouchButtons(void *);
extern void DC_FlushRange(void *, AppWord);
extern void NNS_SndHandleInit(void *);
extern void NNS_SndPlayerSetVolume(void *, int);
extern void NNS_SndPlayerSetTrackPitch(void *, AppWord, AppInt);
extern AppInt Math_Remap(AppInt, AppInt, AppInt, AppInt, AppInt);
void Canvas_Update(void *context)
{
    AppState *state = context;
    if (g_TouchState[2] != 0) {
        if (g_TouchState[3] == 0) {
            AppInt x = g_TouchState[0];
            AppInt y = g_TouchState[1];
            AppInt accepted;
            if (state->previous_x != -1 && state->previous_y != -1) {
                accepted = Canvas_DrawLine(context, state->previous_x, state->previous_y, x, y);
            } else {
                accepted = Canvas_DrawLine(context, x, y, x, y);
            }
            if (accepted != 0) {
                if (g_TouchTriggered != 0) {
                    if (state->setting != 0)
                        Audio_PlaySfx(11);
                } else {
                    if (state->setting != 0 && state->pending == 0) {
                        NNS_SndHandleInit(context);
                        NNS_SndArcPlayerStartSeqArc(context, 0, 13);
                        NNS_SndPlayerSetVolume(context, 110);
                        state->pending = 1;
                    }
                }
                state->unknown_0009c = 1;
            } else {
                if (state->pending != 0) {
                    NNS_SndPlayerStopSeqBySeqArcIdx(0, 13, 4);
                    state->pending = 0;
                }
            }
            if (state->pending != 0) {
                AppWord vertical = (AppWord)y - (AppWord)state->previous_y;
                AppWord horizontal = (AppWord)x - (AppWord)state->previous_x;
                AppInt distance = (AppInt)(horizontal * horizontal + vertical * vertical);
                AppInt value = Math_Remap(Math_ClampInt(distance, 0, 300), 0, 300, 0, 200) - 100;
                if (distance < 2) {
                    NNS_SndPlayerSetVolume(context, 0);
                } else {
                    NNS_SndPlayerSetVolume(context, 100);
                    NNS_SndPlayerSetTrackPitch(context, 0xffffu, value);
                }
            }
            state->previous_x = x;
            state->previous_y = y;
        }
    } else {
        state->previous_x = -1;
        state->previous_y = -1;
        if (state->pending != 0) {
            NNS_SndPlayerStopSeqBySeqArcIdx(0, 13, 4);
            state->pending = 0;
        }
    }
    Canvas_UpdateTouchButtons(context);
    DC_FlushRange(state->storage_000a0, 0x8000);
}
