typedef struct {
    int unknown;
    int outputCount;
    int capacity;
    int inputCount;
    int values[17];
} Transform;

typedef struct {
    unsigned int unknown[5];
    unsigned int samples[13];
} SampleList;

extern short Asri_FixedLog2(unsigned int);
extern const short data_020c7e94[][13];
extern const int data_020c7e64[];

void Asri_ComputeCepstra(Transform *transform, const SampleList *samples, short *output)
{
    int i;
    for (i = 0; i < transform->inputCount; ++i) {
        unsigned int sample = samples->samples[i];
        if (sample)
            transform->values[i] = (Asri_FixedLog2(sample) - 8192) * 2;
    }
    for (i = 0; i < transform->outputCount; ++i) {
        const short *weights = data_020c7e94[i];
        int j = 0;
        int sum = j;
        int inputCount = transform->inputCount;
        for (; j < inputCount; ++j)
            sum += transform->values[j] * weights[j];
        output[i] = ((sum >> 7) * 88) >> data_020c7e64[i];
    }
    output[0] += 192;
}
