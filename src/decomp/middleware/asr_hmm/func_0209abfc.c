#include "energy_tracker.h"

typedef struct {
    int delta;
    int peak;
    int status;
} EnergyResult;

extern void *Asri_MemCpy(void *, const void *, Word);

void Asri_VadUpdate(EnergyInput *input, EnergyResult *result, EnergyState *state)
{
    int active;
    int index;
    Byte allActive;
    Byte anyRecent;
    int peak;

    Asri_VadExtractBandEnergy(input, state);
    if (state->remaining) {
        Asri_VadCalibrateNoise(state->frameCount, 0, state);
        --state->remaining;
        if (!state->remaining) {
            Asri_VadCalibrateNoise(state->frameCount, 1, state);
            if (result) {
                if (state->level > state->threshold->levelThreshold)
                    result->status = 3;
                else
                    result->status = 0;
            }
        } else if (result) {
            result->status = 0;
        }
        if (result) {
            result->delta = 500;
            result->peak = 0;
        }
        return;
    }

    active = Asri_VadClassifyFrame(state);
    for (index = 4; index > 0; --index)
        state->activity[index] = state->activity[index - 1];
    state->activity[0] = active;
    allActive = 1;
    for (index = 0; index < 5; ++index)
        allActive = allActive && state->activity[index];

    for (index = 14; index > 0; --index)
        state->recent[index] = state->recent[index - 1];
    state->recent[0] = allActive;
    anyRecent = 0;
    for (index = 0; index < 15; ++index)
        anyRecent = anyRecent || state->recent[index];

    if (anyRecent) {
        peak = ((Asri_FixedLog2(Asri_Sum4Bands(state->current)) * (short)3) >> 10) - 1;
        if (peak > state->peak)
            state->peak = peak;
        state->delta = state->peak - state->level;
        state->active = 1;
        state->observations = 0;
        state->position = 0;
        result->status = 2;
    } else {
        state->sampleHistory[state->position] = (short)state->sample;
        Asri_MemCpy(state->channelHistory[state->position], state->current, sizeof(state->current));
        state->position = (state->position + 1) % 25;
        ++state->observations;
        if (state->observations > 25) {
            state->midpoint = ((state->midpoint * 15) >> 4) + (state->sampleHistory[state->position] >> 4);
            index = 4;
            --index;
            do {
                state->means[index] = ((state->means[index] * 15) >> 4) +
                                      (state->channelHistory[state->position][index] >> 4);
            } while (index--);
        }
        result->status = 1;
    }
    result->delta = state->delta;
    result->peak = state->peak;
    if (state->level > state->threshold->levelThreshold)
        result->status = 3;
}

