#include "app_state.h"
#include "sdk/nnsys.h"
extern void Audio_Update(AppWord);
extern AppWord g_AudioMgr;
void *Canvas_Destroy(void *context)
{
    NNS_SndPlayerStopSeqBySeqArcIdx(0, 13, 0);
    Audio_Update(g_AudioMgr);
    return context;
}
