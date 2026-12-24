#include "audio_system_fade.h"
#include "handle_ring.h"
extern HandleWord g_AudioStreamHandle;
extern void NNS_SndArcStrmStop(HandleWord *,int),NNS_SndPlayerStopSeqByPlayerNo(int,int),NNS_SndPlayerMoveVolume(void *,int,int);
