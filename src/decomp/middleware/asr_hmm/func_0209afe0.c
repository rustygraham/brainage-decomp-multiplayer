#include "recognition_runtime.h"

extern void *Asri_MemSet(void *, int, unsigned int);

void Asri_VadInit(RecognitionRuntime *runtime, int inputCount, RecognitionConfig *configuration)
{
    Asri_MemSet(runtime, 0, sizeof(*runtime));
    runtime->configuration = configuration;
    runtime->active = configuration;
    runtime->limit = 5000;
    runtime->inputCount = inputCount;
    Asri_VadReset(runtime);
}
