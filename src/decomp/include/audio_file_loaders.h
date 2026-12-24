#include "audio_wave_header.h"
extern AudioWord NNS_SndArcGetFileSize(AudioWord);
extern void *NNSi_SndArcLoadFile(AudioWord,AudioDispose,void *,void *,void *);
extern void NNSi_SndArcWaveArcDisposeCallback(void *,AudioWord,void *,void *),NNSi_SndArcBankDisposeCallback(void *,AudioWord,void *,void *),NNSi_SndArcSeqDisposeCallback(void *,AudioWord,void *,void *);
