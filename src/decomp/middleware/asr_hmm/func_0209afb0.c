#include "recognition_runtime.h"

void Asri_VadResetDefaults(RecognitionRuntime *runtime)
{
    runtime->floor = -100;
    runtime->interval = 500;
    runtime->limit = 5000;
    runtime->enabled = runtime->active->enabled;
}
