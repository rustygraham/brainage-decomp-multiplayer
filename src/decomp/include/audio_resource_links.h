#include "audio_resource_cleanup.h"
typedef struct ResourceChainOwner ResourceChainOwner;
typedef struct ResourceChainLink {ResourceChainOwner *owner;struct ResourceChainLink *next;} ResourceChainLink;
struct ResourceChainOwner {AudioByte prefix[24];ResourceChainLink *head;AudioByte remainder[32];};
typedef struct ResourceChainObject {AudioByte prefix[24];ResourceChainLink links[4];AudioWord count;} ResourceChainObject;
extern void SNDi_LockMutex(void);
extern void SNDi_UnlockMutex(void);
