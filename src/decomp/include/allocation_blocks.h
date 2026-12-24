#include "object_hierarchy.h"
typedef struct AllocationBlock { ListHalf signature,attributes; ObjectWord size; struct AllocationBlock *previous,*next; } AllocationBlock;
typedef struct BlockList { AllocationBlock *head,*tail; } BlockList;
typedef struct BlockLists { BlockList free_blocks,used_blocks; } BlockLists;
typedef struct AllocationHeap { HierarchyObject base; BlockLists lists; } AllocationHeap;
typedef struct AllocationSpan { ListByte *first,*last; } AllocationSpan;
#ifndef NON_MATCHING
typedef char AllocationBlockSize[sizeof(AllocationBlock)==16 ? 1 : -1];
#endif
extern AllocationBlock *NNSi_FndInitExpHeapMBlock(AllocationSpan *,ListHalf);
extern AllocationBlock *NNSi_FndInsertExpHeapMBlock(BlockList *,AllocationBlock *,AllocationBlock *);
extern AllocationBlock *NNSi_FndRemoveExpHeapMBlock(BlockList *,AllocationBlock *);
extern void NNSi_FndGetExpHeapRegionOfMBlock(AllocationSpan *,AllocationBlock *);
extern int NNSi_FndRecycleExpHeapRegion(BlockList *,const AllocationSpan *);
extern void *NNSi_FndAllocExpHeapFromHead(AllocationHeap *,ObjectWord,int);
extern void *NNSi_FndAllocExpHeapFromTail(AllocationHeap *,ObjectWord,int);
extern AllocationHeap *NNSi_FndInitExpHeap(void *,void *,ListHalf);
