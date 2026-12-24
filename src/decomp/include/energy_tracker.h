#ifndef BRAIN_AGE_ENERGY_TRACKER_H
#define BRAIN_AGE_ENERGY_TRACKER_H

typedef unsigned char Byte;
typedef unsigned int Word;
typedef unsigned short Half;

typedef struct {
    Word energy;
    int values[4];
} EnergyFrame;

typedef struct EnergyThreshold {
    int mode;
    Word reserved;
    int levelThreshold;
} EnergyThreshold;

typedef struct {
    int coefficientCount;
    int frameCount;
    int remaining;
    int active;
    Word quiet;
    int sample;
    int ratio;
    int divisor;
    int midpoint;
    Word total;
    Word current[4];
    Word means[4];
    Word variances[4];
    int level;
    int peak;
    int minimumEnergy;
    int delta;
    Byte activity[5];
    Byte recent[15];
    Word reserved7c;
    const EnergyThreshold *threshold;
    int scales[4];
    short framePeaks[16];
    EnergyFrame frames[16];
    short sampleHistory[25];
    short reserved226;
    Word channelHistory[25][4];
    int position;
    int observations;
} EnergyState;

typedef struct {
    Word reserved[2];
    Word sampleCount;
    short *samples;
    Word reserved10;
    int coefficients[1];
} EnergyInput;


void Asri_VadExtractBandEnergy(EnergyInput *, EnergyState *);
void Asri_VadCalibrateNoise(int, int, EnergyState *);
Byte Asri_VadClassifyFrame(EnergyState *);
Word Asri_Sum4Bands(const Word *);
short Asri_FixedLog2(Word);

#endif
