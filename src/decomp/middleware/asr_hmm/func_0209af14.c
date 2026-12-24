#include "recognition_runtime.h"

extern void *Asri_MemSet(void *, int, unsigned int);

void Asri_VadReset(RecognitionRuntime *runtime)
{
    Asri_MemSet(runtime->counters, 0, sizeof(runtime->counters));
    Asri_MemSet(runtime->flags, 0, sizeof(runtime->flags));
    Asri_MemSet(runtime->windows[0], 0, sizeof(runtime->windows[0]));
    Asri_MemSet(runtime->windows[1], 0, sizeof(runtime->windows[1]));
    runtime->reserved20 = 0;
    runtime->reserved4 = 0;
    runtime->reserved58 = 0;
    runtime->reservedC = 0;
    runtime->reserved18 = 0;
    runtime->reserved1C = 0;
    runtime->reserved3BC = 0;
    runtime->reserved3B8 = 0;
    Asri_VadResetDefaults(runtime);
    Asri_MemSet(runtime->data94, 0, sizeof(runtime->data94));
    Asri_MemSet(runtime->dataB4, 0, sizeof(runtime->dataB4));
}
