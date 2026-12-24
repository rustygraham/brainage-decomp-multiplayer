#include "audio_player_init.h"
typedef struct AudioCurve {int start,target,elapsed,duration;} AudioCurve;
extern int NNSi_SndFaderGet(AudioCurve *),_s32_div_f(int,int);
extern void NNSi_SndPlayerInitPlayer(AudioPlayerState *),SND_PrepareSeq(int,void *,AudioWord,void *),SND_SetTrackAllocatableChannel(int,AudioWord,AudioWord);
extern AudioWord SND_GetCurrentCommandTag(void);
