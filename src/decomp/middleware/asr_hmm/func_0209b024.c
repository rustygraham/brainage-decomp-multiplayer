#include "energy_tracker.h"

Byte Asri_VadClassifyFrame(EnergyState *state)
{
    Word score = 0;
    int channel, mode;
    for (channel = 0; channel < 4; ++channel) {
        int difference, shift;
        difference = state->current[channel] - state->means[channel];
        if (difference <= 0)
            difference = 0;
        shift = state->scales[channel];
        if (shift > 0)
            score += (difference * state->variances[channel]) >> shift;
        else
            score += (difference * state->variances[channel]) << -shift;
    }
    mode = state->threshold->mode;
    switch (mode) {
    case 1:
        break;
    case 2: {
        int threshold;
        if ((int)Asri_Sum4Bands(state->current) < state->minimumEnergy)
            score = 0;
        threshold = (state->midpoint * 7) / 4;
        if (threshold >= 1500)
            threshold = 1500;
        if (state->sample < threshold)
            score = 0;
        break;
    }
    case 3: {
        int threshold = state->midpoint * 3;
        Word total = state->total;
        int lowGate = (Word)threshold <= total;
        int minimumEnergy = 5000;
        if (total >= (Word)minimumEnergy)
            minimumEnergy = 150000;
        if (total > 1500) {
            threshold = (state->midpoint * 12) >> 3;
            if (threshold <= 1500)
                threshold = 1500;
        } else {
            if (threshold >= (lowGate ? 5000 : 1500))
                threshold = lowGate ? 5000 : 1500;
        }
        if (total > 1500)
            score = score > 25;
        else
            score = 1;
        if ((int)Asri_Sum4Bands(state->current) < minimumEnergy)
            score = 0;
        if (state->sample < threshold)
            score = 0;
        break;
    }
    }
    return score >= state->quiet;
}
