typedef unsigned char ListByte;
typedef unsigned short ListHalf;
typedef struct IntrusiveList { void *head,*tail; ListHalf count,offset; } IntrusiveList;
typedef struct ObjectLink { void *previous,*next; } ObjectLink;
#ifndef NON_MATCHING
typedef char IntrusiveListSize[sizeof(IntrusiveList)==12 ? 1 : -1];
#endif
static inline ObjectLink *link_of(IntrusiveList *list,void *object) { return (ObjectLink *)((ListByte *)object+list->offset); }
extern void NNSi_FndSetFirstObject(IntrusiveList *,void *);
extern void NNS_FndPrependListObject(IntrusiveList *,void *);
extern void NNS_FndAppendListObject(IntrusiveList *,void *);
