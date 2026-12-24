#include "intrusive_list.h"
#include "audio_boundaries.h"
typedef void (*AudioDispose)(void *,AudioWord,void *,void *);
typedef struct AudioHeap {void *frame;IntrusiveList states;} AudioHeap;
typedef struct AudioHeapState {IntrusiveList records;ObjectLink link;} AudioHeapState;
typedef struct AudioRecord {ObjectLink link;AudioWord size;AudioDispose dispose;void *user1,*user2;AudioWord padding[2];} AudioRecord;
extern void NNS_FndInitList(IntrusiveList *,ListHalf);
extern void *NNS_FndGetPrevListObject(IntrusiveList *,void *),*NNS_FndAllocFromFrmHeapEx(void *,AudioWord,int);
extern int NNSi_SndHeapCreateSection(void *);
extern void NNSi_SndHeapInitSection(void *);
extern void *NNS_SndHeapAlloc(void *,AudioWord,AudioDispose,void *,void *);
extern int FS_SeekFile(void *,int,int);
extern AudioWord FS_ReadFile(void *,void *,AudioWord);
extern void NNSi_SndArcInfoDisposeCallback(void *,AudioWord,void *,void *),NNSi_SndArcFatDisposeCallback(void *,AudioWord,void *,void *),NNSi_SndArcSymbolDisposeCallback(void *,AudioWord,void *,void *);
