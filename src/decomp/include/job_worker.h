#include "message_queue.h"
typedef struct WorkerJob { unsigned char done,unknown[3]; SchedulerWord arguments[6]; } WorkerJob;
typedef struct JobWorker { SchedulerThread thread; void *stack; MessageQueue queue; SchedulerWord buffer[4]; WorkerJob *jobs[4]; SchedulerWord read,write; int outstanding; } JobWorker;
#ifndef NON_MATCHING
typedef char WorkerJobSize[sizeof(WorkerJob)==28?1:-1];
typedef char JobWorkerSize[sizeof(JobWorker)==0xd8?1:-1];
#endif
extern JobWorker *g_JobWorker;
extern int OS_ReceiveMessage(MessageQueue *,SchedulerWord *,int),OS_JamMessage(MessageQueue *,SchedulerWord,int),OS_SendMessage(MessageQueue *,SchedulerWord,int);
extern void OS_InitMessageQueue(MessageQueue *,SchedulerWord *,int);
extern void Image_ScaleTiled4bpp(SchedulerWord,SchedulerWord,SchedulerWord,SchedulerWord,SchedulerWord,SchedulerWord);
extern int JobWorker_SendMessage(JobWorker *,WorkerJob *);
extern void JobWorker_ThreadMain(void);
extern void *AppHeap_AllocArray(SchedulerWord),*AppHeap_AllocObj(SchedulerWord);
extern void AppHeap_FreeArray(void *),AppHeap_FreeObj(void *);
extern int OS_IsThreadTerminated(SchedulerThread *);
extern void OS_JoinThread(SchedulerThread *),OS_WakeupThreadDirect(SchedulerThread *),OS_CreateThread(SchedulerThread *,SchedulerWord,void *,void *,SchedulerWord,SchedulerWord);
