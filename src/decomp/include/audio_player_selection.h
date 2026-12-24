#include "audio_public_loaders.h"
typedef struct AudioPlayerState AudioPlayerState;
typedef struct AudioPlayerHeap {ObjectLink link;void *heap;AudioPlayerState *state;} AudioPlayerHeap;
typedef struct AudioPlayerSlot {IntrusiveList active,heaps;AudioWord limit;AudioByte remaining[8];} AudioPlayerSlot;
struct AudioPlayerState {void *handle;AudioPlayerSlot *owner;AudioPlayerHeap *heap;AudioByte opaque0c[16];AudioWord curve[4];AudioByte status,started,priority,flag;AudioWord token;AudioHalf half34;AudioByte opaque36[6];AudioByte index,rank;AudioHalf half3e;AudioByte volume0,volume1;};
extern AudioPlayerSlot data_020e11f4[];
extern void *NNS_FndGetNextListObject(IntrusiveList *,void *);
extern void NNS_FndRemoveListObject(IntrusiveList *,void *),NNS_SndHeapClear(void *),NNSi_SndFaderInit(void *),NNSi_SndFaderSet(void *,int,int);
extern void NNS_SndHandleReleaseSeq(void *),NNSi_SndPlayerForceStopSeq(void *),NNSi_SndPlayerInsertPlayerList(AudioPlayerSlot *,AudioPlayerState *);
extern AudioPlayerState *NNSi_SndPlayerAllocPlayer(int);
