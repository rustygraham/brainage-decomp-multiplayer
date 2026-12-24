#include "audio_heap.h"
typedef struct ResourceCursor {AudioWord index,position;} ResourceCursor;
typedef struct ResourceEntry {AudioByte type,unknown;AudioHalf id,key,extra[3];} ResourceEntry;
extern ResourceCursor SND_GetFirstInstDataPos(void);
extern int SND_GetNextInstData(void *,ResourceEntry *,ResourceCursor *);
extern void *SND_GetWaveDataAddress(void *,AudioWord);
extern AudioWord SND_GetWaveDataCount(void *);
extern void SND_SetWaveDataAddress(void *,AudioWord,void *),DC_StoreRange(void *,AudioWord),SND_InvalidateWaveData(void *,void *);
extern int NNSi_SndArcLoadSingleWave(void *,AudioWord,AudioWord,void *);
extern AudioWord NNS_SndArcReadFile(AudioWord,void *,AudioWord,AudioWord);
extern void NNSi_SndArcSingleWaveDisposeCallback(void *,AudioWord,void *,void *);
