#include "recognition_factory.h"

typedef struct {
    int unknown;
    int outputCount;
    int capacity;
    int inputCount;
    int values[17];
} Transform;

extern void Asri_InitCepstraTransform(Transform *, const void *, int);
extern void *Asri_MemSet(void *, int, unsigned int);

void Asri_EngineInit(unsigned char *work, RecognitionConfig *configuration, int reserved2, int reserved3, int reserved4)
{
    int inputs;
    Asri_MemSet(work, 0, 0x31d1c);
    *(unsigned char **)(work + 0xfb9c) = work + 0xfb6c;
    *(RecognitionConfig **)(work + 0x51e0) = configuration;
    inputs = Asri_FilterbankGetBandCount();
    Asri_InitCepstraTransform((Transform *)work, configuration, inputs);
    *(int *)(work + 0x51e8) = inputs;
    *(unsigned char **)(work + 0x51f4) = work + 0x5a66;
    *(int *)(work + 0x51f0) = 0x80;
    (*(RecognitionConfig **)(work + 0x51e0))->enabled = 1;
    (*(RecognitionConfig **)(work + 0x51e0))->timeout = 60;
    (*(RecognitionConfig **)(work + 0x51e0))->mode = 3;
    Asri_VadInit((RecognitionRuntime *)(work + 0x54), inputs, configuration);
    work[0x693a] = 1;
    Asri_MemSet(*(unsigned char **)(work + 0xfb9c), 0, 0x30);
    Asri_MemSet(work + 0xfb3c, 0, 0x30);
    *(int *)(work + 0xfbd4) = 0;
}


