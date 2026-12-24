#include "portable_types.h"
typedef struct {
    unsigned char prefix[0xf000];
    struct {
        unsigned char reserved[0xb3c];
        int sum;
    } upper;
} LateContext;

extern int _s32_div_f(int, int);

typedef struct {
    int partitions;
    int code_count;
    const void *codes;
} FeatureModel;

#define WIDTH(n) ((n >= 0 && n <= 0 ? 4 : 0) + (n >= 1 && n <= 2 ? 7 : 0)   \
                  + (n >= 3 && n <= 11 ? 8 : 0) + (n >= 12 && n <= 12 ? 5 : 0) \
                  + (n >= 13 && n <= 14 ? 8 : 0) + (n >= 15 && n <= 23 ? 9 : 0) \
                  + (n >= 24 && n <= 24 ? 6 : 0) + (n >= 25 && n <= 26 ? 9 : 0) \
                  + (n >= 27 && n <= 35 ? 10 : 0))

void Asri_AccumulateAdaptationStats(unsigned char *context, const short *samples)
{
    unsigned char *bank = context + 0x418;
    int best = -100000000;
    const FeatureModel *model;
    int count = *(int *)(bank + 4);
    int i = count - 1;
    const int *scores = (const int *)(context + 0xf90) + i;
    int part;
    unsigned short best_index = 0;
    int bin;

    model = (const FeatureModel *)(bank + 0x2c);
    if (count) {
        do {
            int score = *scores;
            if (score && score >= best) {
                best_index = i;
                best = score;
            }
            --scores;
        } while (i--);
    }
    if (best == -100000000)
        return;

    bin = 0;
    part = 0;
    while (bin < 12 && part < model->partitions) {
        const short *target;
        int length;
        if (model->code_count == 256) {
            const unsigned char *codes = (const unsigned char *)model->codes;
            const short *row = *(const short **)(bank + 0x24) + bin;
            int code = codes[best_index * model->partitions + part];
            target = row + code * 36;
        } else {
            const unsigned short *codes = (const unsigned short *)model->codes;
            const short *row = *(const short **)(bank + 0x24) + bin;
            int code = codes[best_index * model->partitions + part];
            target = row + code * 36;
        }
        length = _s32_div_f(36, model->partitions);
        while (bin < 12 && length--) {
            int width = WIDTH(bin);
            int *other = *(int **)(context + 0xfb9c);
            other[bin] += (unsigned int)*target++ << (8 - width);
            ++bin;
        }
        ++part;
    }
    i = 12;
    while (i--) {
        int width = WIDTH(i);
        ((LateContext *)(uptr)((unsigned int)(uptr)context + ((unsigned int)i << 2)))->upper.sum += (unsigned int)samples[i] << (8 - width);
    }
    ++*(int *)(context + 0xfbd4);
}
