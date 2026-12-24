#include "stream_job_pool.h"
#include "message_queue.h"
extern void NNSi_SndArcStrmThread(void *);
extern void OS_CreateThread(SchedulerThread *,SchedulerWord,void *,void *,SchedulerWord,SchedulerWord),OS_WakeupThreadDirect(SchedulerThread *);
