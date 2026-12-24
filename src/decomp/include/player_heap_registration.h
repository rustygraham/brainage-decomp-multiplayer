#include "audio_curve_prepare.h"
typedef struct PlayerHeapRecord {AudioPlayerHeap base;AudioWord player;} PlayerHeapRecord;
extern void NNSi_SndPlayerHeapDisposeCallback(void *,AudioWord,void *,void *);
extern void *NNS_SndHeapCreate(void *,AudioWord);
extern void NNS_SndHeapDestroy(void *);
