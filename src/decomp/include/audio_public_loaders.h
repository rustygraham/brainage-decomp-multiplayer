#include "audio_sequence_dispatch.h"
typedef struct PlayInfo {AudioWord offset;AudioHalf bank;AudioByte volume,priority,player,selector;} PlayInfo;
extern int NNSi_SndArcLoadGroup(int,void *);
extern void *NNSi_SndPlayerAllocSeqPlayer(void *,int,int),*NNSi_SndPlayerAllocHeap(int,void *);
extern void NNSi_SndPlayerFreeSeqPlayer(void *),NNSi_SndPlayerStartSeq(void *,void *,AudioWord,void *),NNS_SndPlayerSetInitialVolume(void *,int),NNS_SndPlayerSetChannelPriority(void *,int),NNS_SndPlayerSetSeqArcNo(void *,int,int),NNS_SndPlayerSetSeqNo(void *,int);
extern PlayInfo *NNSi_SndSeqArcGetSeqInfo(void *,AudioWord);
extern int NNSi_SndArcPlayerStartSeqArcEx(void *,int,int,int,PlayInfo *,void *,int,int),NNSi_SndArcPlayerStartSeqEx(void *,int,int,int,PlayInfo *,int);
