#include "audio_heap.h"
extern void NNS_FndRemoveListObject(IntrusiveList *,void *),NNS_FndFreeToFrmHeap(void *,AudioWord);
extern void NNSi_SndHeapFlushAndWait(void),NNS_SndHeapClear(void *);
extern AudioWord SND_GetCurrentCommandTag(void);
extern int SND_FlushCommand(int);
extern void SND_WaitForCommandProc(AudioWord);
