#include "sound_queue_tokens.h"
extern int data_020d2fc8,data_020d2fcc,data_020d2fd0;
extern SoundCommand *data_020d2fd8[9];
extern AudioByte data_020d3280[];
extern void DC_FlushRange(void *,AudioWord),OS_SpinWait(AudioWord);
extern AudioWord SNDi_GetFinishedCommandTag(void);
