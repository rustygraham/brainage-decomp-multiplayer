#include "audio_stream_teardown.h"
typedef struct StreamJob {ObjectLink link;StreamPlayer *owner;} StreamJob;
extern void NNSi_SndArcStrmFreeCommand(StreamJob *),NNS_SndStrmFreeChannel(void *);
