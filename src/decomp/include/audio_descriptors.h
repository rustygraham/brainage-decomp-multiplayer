#include "audio_entries.h"
typedef struct DescriptorPayload {AudioHalf words[5];} DescriptorPayload;
typedef struct DescriptorRange {AudioByte first,last;ResourceEntry entries[1];} DescriptorRange;
typedef struct DescriptorRegions {AudioByte ends[8];ResourceEntry entries[1];} DescriptorRegions;
extern void SNDi_LockMutex(void),SNDi_UnlockMutex(void);
