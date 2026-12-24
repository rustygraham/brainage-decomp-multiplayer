#include "app_audio_controls.h"

typedef union StreamPlayerFlags {
    AudioWord word;
    struct {
#ifdef AVOID_UB
        unsigned active:1, playing:1, pending:1, fading:1;
#else
        signed active:1, playing:1, pending:1, fading:1;
#endif
        unsigned rest:28;
    } bits;
} StreamPlayerFlags;

typedef struct StreamRefreshInput {
    AudioWord value, stream;
} StreamRefreshInput;

typedef struct StreamRefreshOutput {
    AudioWord stream, time;
} StreamRefreshOutput;

typedef int (*StreamRefreshCallback)(int, StreamRefreshInput *, StreamRefreshOutput *, AudioWord);

typedef struct StreamPlayer {
    AudioByte prefix[0xa0];
    AudioWord fileOffset;
    AudioByte opaque_a4[0x18];
    AudioByte encoding, padBd[3];
    unsigned short rate;
    AudioByte opaque_c2[0x22];
    AudioCurve curve;
    AudioByte opaque_f4[24];
    volatile StreamPlayerFlags flags;
    AudioWord remaining, ready, field118, references;
    AudioByte flag120, pad121, channelIds[6];
    AudioWord field128, field12c;
    AudioByte opaque_130[8];
    StreamRefreshCallback refresh;
    AudioWord refreshArgument, stream, refreshValue;
    HandleWord *handle;
    AudioWord field14c;
    int volume, cached;
    AudioWord opaque158;
} StreamPlayer;

#ifndef NON_MATCHING
typedef char StreamPlayerSize[sizeof(StreamPlayer)==0x15c?1:-1];
#endif
extern StreamPlayer data_020e2058[4];
extern void NNSi_SndArcStrmForceStop(StreamPlayer *), NNSi_SndArcStrmStop(StreamPlayer *, int);
