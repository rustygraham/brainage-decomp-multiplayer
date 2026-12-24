#include "allocation_blocks.h"
typedef struct AllocationControl { BlockLists lists; ListHalf group,policy; } AllocationControl;
#ifndef NON_MATCHING
typedef char AllocationControlSize[sizeof(AllocationControl)==20 ? 1 : -1];
#endif
extern void NNSi_FndInitHeapHead(HierarchyObject *,ObjectWord,ObjectWord,ObjectWord,ListHalf);
extern void *NNSi_FndAllocExpHeapUsedBlockFromFreeBlock(AllocationControl *,AllocationBlock *,ListByte *,ObjectWord,ListHalf);
