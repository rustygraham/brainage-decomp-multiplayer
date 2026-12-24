#include "object_hierarchy.h"
typedef struct FrameState { ObjectWord tag; ListByte *front,*back; struct FrameState *previous; } FrameState;
typedef struct FrameControl { ListByte *front,*back; FrameState *state; } FrameControl;
typedef struct FrameHeap { HierarchyObject base; FrameControl control; } FrameHeap;
#ifndef NON_MATCHING
typedef char FrameHeapSize[sizeof(FrameHeap)==48?1:-1];
#endif
extern void NNSi_FndFreeFrmHeapHead(FrameHeap *),NNSi_FndFreeFrmHeapTail(FrameHeap *);
extern void *NNSi_FndAllocFrmHeapFromTail(FrameControl *,ObjectWord,int),*NNSi_FndAllocFrmHeapFromHead(FrameControl *,ObjectWord,int);
extern FrameHeap *NNSi_FndInitFrmHeap(void *,void *,ListHalf);
extern void NNSi_FndInitHeapHead(HierarchyObject *,ObjectWord,ObjectWord,ObjectWord,ListHalf);
extern void MIi_CpuClear32(ObjectWord,void *,ObjectWord);
