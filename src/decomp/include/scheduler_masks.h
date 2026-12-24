typedef unsigned int SchedulerWord;
typedef unsigned short SchedulerHalf;
typedef struct SchedulerContext { SchedulerWord status,r[13],sp,lr,pc,supervisor_sp,opaque[7]; } SchedulerContext;
typedef struct SchedulerMutex SchedulerMutex;
typedef struct SchedulerThread { SchedulerContext context; SchedulerWord state; struct SchedulerThread *next; SchedulerWord id,priority,flags; SchedulerMutex *unknown78,*unknown7c,*unknown80; unsigned char *stack_first,*stack_last; SchedulerWord unknown8c; SchedulerHalf join_mask,unknown92; } SchedulerThread;
typedef void (*SchedulerCallback)(SchedulerThread *,SchedulerThread *);
typedef struct SchedulerState { SchedulerHalf requested,unknown2,depth,unknown6; SchedulerThread *current,*threads; SchedulerCallback callback; SchedulerThread *slots[16]; } SchedulerState;
extern SchedulerState data_020d2c50;
extern SchedulerThread **data_020d2c44;
extern SchedulerWord OS_DisableInterrupts(void);
extern void OS_RestoreInterrupts(SchedulerWord),OSi_RescheduleThread(void);

extern SchedulerWord data_020d2c40;
extern SchedulerCallback data_020d2c4c;
extern SchedulerWord OS_GetProcMode(void);
extern SchedulerThread *OS_SelectThread(void);
extern int OS_SaveContext(SchedulerThread *);
extern void OS_LoadContext(SchedulerThread *);

extern void OS_SleepThread(void *),OS_ExitThread(void),OSi_InsertThreadToList(SchedulerThread *),OSi_RemoveThreadFromList(SchedulerThread *);
extern int OSi_GetUnusedThreadId(void);
extern void OS_InitContext(SchedulerContext *,SchedulerWord,void *),MIi_CpuClear32(SchedulerWord,void *,SchedulerWord);
#ifndef NON_MATCHING
typedef char SchedulerContextSize[sizeof(SchedulerContext)==0x64?1:-1];
typedef char SchedulerThreadSize[sizeof(SchedulerThread)==0x94?1:-1];
#endif

struct SchedulerMutex { SchedulerHalf mask,unknown2; SchedulerThread *owner; SchedulerWord depth; SchedulerMutex *previous,*next; };
extern SchedulerThread *data_020d2c64[16];
extern void OSi_UnlockAllMutex(SchedulerThread *),OS_WakeupThread(void *),OS_Terminate(void);
extern SchedulerMutex *OSi_DequeueHead(SchedulerThread *);
extern void OSi_DequeueItem(SchedulerThread *,SchedulerMutex *),OSi_EnqueueTail(SchedulerThread *,SchedulerMutex *);
