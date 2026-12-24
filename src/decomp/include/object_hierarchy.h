#include "intrusive_list.h"
typedef unsigned int ObjectWord;
typedef struct HierarchyObject { ObjectWord tag; ObjectLink link; IntrusiveList children; ObjectWord first,last; union { ObjectWord raw; struct { ObjectWord value:8,reserved:24; } bits; } flags; } HierarchyObject;
#ifndef NON_MATCHING
typedef char HierarchyObjectSize[sizeof(HierarchyObject)==36 ? 1 : -1];
#endif
extern ObjectWord data_020e0d4c;
extern IntrusiveList data_020e0d50;
extern void *NNS_FndGetNextListObject(IntrusiveList *,void *);
extern void NNS_FndRemoveListObject(IntrusiveList *,void *);
extern void NNS_FndInitList(IntrusiveList *,ListHalf);
extern HierarchyObject *NNSi_FndFindContainHeap(IntrusiveList *,ObjectWord);
extern IntrusiveList *NNSi_FndFindListContainHeap(HierarchyObject *);
