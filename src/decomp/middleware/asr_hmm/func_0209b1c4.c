#include "energy_tracker.h"

extern Word _u32_div_f(Word, Word);
extern int _s32_div_f(int, int);
extern const Half data_020c8354[];
extern const Half data_020c8388[];
extern const Half data_020c8408[];

void Asri_VadCalibrateNoise(int unusedFrameCount, int mode, EnergyState *state)
{
    Word threshold, total;
    int count;
    int channel;
    int frameIndex;
    const char *frame;

    if (mode == 0)
        return;
    if (mode != 1)
        return;

    threshold = (state->frames[7].energy >> 1) + (state->frames[8].energy >> 1);
    total = 0;
    count = 16;
    while (state->frames[count - 1].energy / 10 > threshold && count)
        --count;
    if (!count)
        return;
    frameIndex = count - 1;
    if (count) {
        frame = (const char *)state + 0xb8 + frameIndex * sizeof(EnergyFrame);
        do {
            channel = 4;
            --channel;
            do {
                int value = ((const int *)frame)[channel];
                state->means[channel] += value;
                value >>= 6;
                state->variances[channel] += (Word)value * (Word)value;
            } while (channel--);
            frame -= sizeof(EnergyFrame);
        } while (frameIndex--);
    }

    {
        int index;
        Word scaledMean;
        char *element;
        for (index = 0; index < 4; ++index) {
            Word mean;
            int variance, exponent, scale, mantissa, scaleExponent;
            element = (char *)state + index * sizeof(Word);
            *(Word *)(element + 0x38) = _u32_div_f(*(Word *)(element + 0x38), count);
            scaledMean = *(Word *)(element + 0x38) >> 6;
            *(Word *)(element + 0x48) = _u32_div_f(*(Word *)(element + 0x48), count);
            variance = state->variances[index] - scaledMean * scaledMean;
            if (variance < 0)
                variance = 0;
            state->variances[index] = variance;
            mean = state->means[index];
            total += mean ? mean : -mean;
            if (state->variances[index] > 1048576)
                state->variances[index] = 1048576;
            else if (state->variances[index] < 10)
                state->variances[index] = 10;
            if (state->means[index] < 5)
                state->means[index] = 5;
            mantissa = state->variances[index];
            exponent = 0;
            while (mantissa & ~63) {
                ++exponent;
                mantissa >>= 1;
            }
            scale = data_020c8388[mantissa] * data_020c8354[exponent];
            scaleExponent = 0;
            while (scale & ~63) {
                ++scaleExponent;
                scale >>= 1;
            }
            state->scales[index] = scaleExponent + 9;
            state->variances[index] = data_020c8408[scale] + 1;
        }
    }
    state->level = (Asri_FixedLog2(Asri_Sum4Bands(state->means)) * (short)3) >> 10;
    if (total < 10)
        state->quiet = 1;
    state->ratio = _s32_div_f(state->ratio, state->divisor);
    state->midpoint = (state->framePeaks[7] + state->framePeaks[8]) >> 1;
    state->total = Asri_Sum4Bands(state->means);
}
