#include "audio_setup.h"
#include "handle_ring.h"

extern HandleWord g_AudioStreamHandle;
extern void NNS_SndMain(void);
extern void NNS_SndPlayerMoveVolume(HandleWord *, int, int);
extern void NNS_SndPlayerStopSeqByPlayerNo(int, int);
extern void NNS_SndArcStrmStop(HandleWord *, int);

AudioSetupPrefix *Audio_Create(AudioSetupPrefix *state) {
    Audio_InitSoundSystem(state, 1, 1);
    return state;
}

void Audio_ResetHandleRing(void *unused) {
    (void)unused;
    g_AudioHandleRingIdx = 0;
}

void Audio_Update(void *unused) {
    (void)unused;
    NNS_SndMain();
}

void Audio_InitSoundSystem(AudioSetupPrefix *state, int large, int option) {
    AudioWord size = large ? 0x140000 : 0x50000;
    state->buffer = AppHeap_Alloc(size, -32);
    NNS_SndInit();
    state->heap = NNS_SndHeapCreate(state->buffer, size);
    if (large) {
        NNS_SndArcInit((AudioByte *)state + 8, data_020cc848, state->heap, 0);
    } else {
        NNS_SndArcInit((AudioByte *)state + 8, data_020cc864, state->heap, 0);
    }
    NNS_SndArcPlayerSetup(state->heap);
    if (option) {
        NNS_SndArcStrmInit(10, state->heap);
    } else {
        NNS_SndArcStrmSetupPlayer(state->heap);
    }
    NNS_SndArcLoadGroup(0, state->heap);
}

HandleWord *Audio_PlaySeq(int argument) {
    HandleWord *handle = &g_AudioHandleRing[g_AudioHandleRingIdx];
    NNS_SndHandleInit(handle);
    NNS_SndArcPlayerStartSeq(handle, argument);
    switch (argument) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        g_AudioBgmHandle = *handle;
        break;
    }
    g_AudioHandleRingIdx++;
    if (g_AudioHandleRingIdx >= 16) {
        g_AudioHandleRingIdx = 0;
    }
    return handle;
}

HandleWord *Audio_PlaySfx(int argument) {
    HandleWord *handle = &g_AudioHandleRing[g_AudioHandleRingIdx];
    NNS_SndHandleInit(handle);
    NNS_SndArcPlayerStartSeqArc(handle, 0, argument);
    g_AudioHandleRingIdx++;
    if (g_AudioHandleRingIdx >= 16) {
        g_AudioHandleRingIdx = 0;
    }
    return handle;
}

void Audio_FadeBgmVolume(int value, int duration) {
    NNS_SndPlayerMoveVolume(&g_AudioBgmHandle, value, duration);
}

void Audio_StopBgm(int duration) {
    NNS_SndPlayerStopSeqByPlayerNo(0, duration);
    NNS_SndPlayerStopSeqByPlayerNo(1, duration);
    NNS_SndPlayerStopSeqByPlayerNo(2, duration);
}

void Audio_StopStream(void) {
    NNS_SndArcStrmStop(&g_AudioStreamHandle, 0);
}
