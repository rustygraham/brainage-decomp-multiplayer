#include "audio_boundaries.h"

typedef AudioWord (*AudioBufferAllocator)(AudioWord, int, int);
typedef AudioWord (*AudioBufferRelease)(AudioWord);
typedef struct AudioRampConfig {
    AudioWord value, limit;
    int enabled;
    AudioWord alternate;
    AudioHalf kind, reserved;
    AudioWord base;
} AudioRampConfig;

extern AudioRampConfig data_020d2158[5];
extern AudioRampConfig *data_020d2144[5];
extern AudioRampConfig *data_020d213c[2];
extern AudioRampConfig data_020d2170, data_020d2188;
extern AudioHalf data_020e0d5c;
extern AudioWord data_020e0d60[3];
extern AudioBufferAllocator data_020d212c, data_020d2134;
extern AudioBufferRelease data_020d2130, data_020d2138;
extern AudioWord NNS_GfdAllocFrmTexVram(AudioWord, int, int), NNS_GfdAllocFrmPlttVram(AudioWord, int, int);
extern AudioWord NNS_GfdFreeFrmTexVram(AudioWord), NNS_GfdFreeFrmPlttVram(AudioWord);
extern void NNS_GfdResetFrmTexVramState(void), NNSi_GfdSetTexNrmSearchArray(int, int, int, int, int), NNS_GfdResetFrmPlttVramState(void);
