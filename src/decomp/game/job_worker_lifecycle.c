#include "job_worker.h"
#include "portable_types.h"

JobWorker *JobWorker_Create(JobWorker *worker) {SchedulerWord i;g_JobWorker=worker;OS_InitMessageQueue(&worker->queue,worker->buffer,4);worker->stack=AppHeap_AllocArray(0x4000);OS_CreateThread(&worker->thread,(SchedulerWord)(uptr)JobWorker_ThreadMain,0,(unsigned char *)worker->stack+0x4000,0x4000,20);OS_WakeupThreadDirect(&worker->thread);for(i=0;i<4;i++)worker->jobs[i]=AppHeap_AllocObj(28);worker->read=0;worker->write=0;worker->outstanding=0;return worker;}

JobWorker *JobWorker_Destroy(JobWorker *worker) {SchedulerWord i;if(!OS_IsThreadTerminated(&worker->thread)){OS_JamMessage(&worker->queue,0,1);OS_JoinThread(&worker->thread);}for(i=0;i<4;i++)AppHeap_FreeObj(worker->jobs[i]);AppHeap_FreeArray(worker->stack);worker->stack=0;g_JobWorker=0;return worker;}
