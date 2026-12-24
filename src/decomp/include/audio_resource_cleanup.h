#include "audio_entries.h"
extern AudioWord OS_DisableInterrupts(void);
extern void OS_RestoreInterrupts(AudioWord);
extern AudioArchive *NNS_SndArcSetCurrent(AudioArchive *);
extern void *NNS_SndArcGetFileAddress(AudioWord);
extern void NNS_SndArcSetFileAddress(AudioWord,void *),NNSi_SndArcDisposeCallback(void *,AudioArchive *,AudioWord);
extern void SND_DestroyWaveArc(void *),SND_DestroyBank(void *),SND_InvalidateBankData(void *,void *),SND_InvalidateSeqData(void *,void *);
