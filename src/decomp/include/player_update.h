#include "player_slot_controls.h"
extern const short data_020c5c98[];
extern AudioWord SND_GetPlayerStatus(void);
extern int SND_IsFinishedCommandTag(AudioWord),NNSi_SndFaderIsFinished(AudioCurve *);
extern void NNSi_SndFaderUpdate(AudioCurve *),SND_StartPreparedSeq(int);
