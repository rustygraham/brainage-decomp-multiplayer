#include "sound_batch.h"
typedef struct SoundSharedRow {short ids[16];AudioWord value;} SoundSharedRow;
typedef struct SoundSharedState {AudioWord completed,active;AudioHalf half8,halfA;AudioByte opaque[20];SoundSharedRow rows[16];short tail[16];} SoundSharedState;
extern SoundSharedState data_020d3000,*data_020d4ae0;
extern void SNDi_InitPxi(void),SNDi_InitSharedWork(SoundSharedState *),DC_InvalidateRange(void *,AudioWord);
