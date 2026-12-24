typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed long s32;
typedef unsigned long u32;

typedef struct {
    u32 pad00;
    u32 pad04;
    u32 numSamples;
    s16 *samples;
    u32 pad10;
    s32 data[1];
} UnkArg0;

typedef struct {
    u32 total;
    u32 bands[4];
} BandEntry;

typedef struct {
    s32 fftSize;
    s32 calibTotal;
    s32 calibRemain;
    u32 pad0c;
    u32 pad10;
    s32 peak;
    s32 dcSum;
    s32 sampleCount;
    u32 pad20;
    u32 pad24;
    u32 bands[4];
    u8 pad38[0x5c];
    s16 peaks[16];
    BandEntry entries[1];
} UnkArg1;

extern u32 Asri_Sum4Bands(const u32 *bands);
extern int Asri_MemCpy(void *dst, const void *src, u32 size);

#define ABS_VAL(x) ((x) > 0 ? (x) : -(x))

void Asri_VadExtractBandEnergy(UnkArg0 *a0, UnkArg1 *a1) {
    u32 count;
    s32 blockLen;
    s16 *p;
    s32 maxVal = 0;
    s32 j;
    u32 sum;
    s32 offset;
    s32 i;

    blockLen = a1->fftSize >> 2;
    count = a0->numSamples;
    p = a0->samples;

    while (count--) {
        s32 v;
        if (a1->calibRemain != 0) {
            a1->dcSum += *p;
        } else {
            *p = (s16)(*p - a1->dcSum);
        }
        v = *p;
        if (ABS_VAL(v) > ABS_VAL(maxVal)) {
            maxVal = v;
        }
        p++;
    }

    if (a1->calibRemain != 0) {
        a1->sampleCount += a0->numSamples;
    }
    a1->peak = ABS_VAL(maxVal);

    for (i = 0, offset = 0; i < 4; i++, offset += blockLen) {
        sum = 0;
        for (j = 0; j < blockLen; j++) {
            u32 k = (u32)(j + offset);
            s32 val = a0->data[k] >> 7;
            sum += val * val;
        }
        a1->bands[i] = sum >> 1;
    }

    if (a1->calibRemain != 0) {
        s32 idx = a1->calibTotal - a1->calibRemain;
        a1->peaks[idx] = (s16)a1->peak;
        while (idx > 0 && a1->peaks[idx] < a1->peaks[(u32)(idx - 1)]) {
            s16 tmp = a1->peaks[(u32)(idx - 1)];
            a1->peaks[(u32)(idx - 1)] = a1->peaks[idx];
            a1->peaks[idx] = tmp;
            idx--;
        }

        {
            s32 prev;
            idx = a1->calibTotal - a1->calibRemain;
            a1->entries[idx].total = Asri_Sum4Bands(a1->bands);
            Asri_MemCpy(a1->entries[idx].bands, a1->bands, sizeof(a1->bands));
            while (idx > 0 && (prev = idx - 1, a1->entries[idx].total < a1->entries[prev].total)) {
                BandEntry tmpBand;
                Asri_MemCpy(&tmpBand, &a1->entries[prev], sizeof(BandEntry));
                Asri_MemCpy(&a1->entries[prev], &a1->entries[idx], sizeof(BandEntry));
                Asri_MemCpy(&a1->entries[idx], &tmpBand, sizeof(BandEntry));
                idx--;
            }
        }
    }
}
