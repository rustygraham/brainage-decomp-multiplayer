#include "audio_boundaries.h"
void *AppHeap_Alloc(AudioWord size,int alignment){if(alignment==0)return NNS_FndAllocFromExpHeapEx(g_AppHeapHandle,size,4);return NNS_FndAllocFromExpHeapEx(g_AppHeapHandle,size,alignment);}
