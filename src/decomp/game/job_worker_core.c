#include "job_worker.h"
#include "portable_types.h"

int JobWorker_PollBusy(JobWorker *worker) { int result=0; while(worker->outstanding>0) {WorkerJob *job=worker->jobs[worker->read];if(job->done){worker->read++;worker->outstanding--;if(worker->read>=4)worker->read=0;}else {result=1;break;}}return result; }

int JobWorker_Enqueue(JobWorker *worker,SchedulerWord a,SchedulerWord b,SchedulerWord c,SchedulerWord d,SchedulerWord e,SchedulerWord f) { int result=0; if((SchedulerWord)worker->outstanding<4U) {WorkerJob *job=worker->jobs[worker->write];job->done=0;job->arguments[0]=a;job->arguments[1]=b;job->arguments[2]=c;job->arguments[3]=d;job->arguments[4]=e;job->arguments[5]=f;if(JobWorker_SendMessage(worker,job)){worker->write++;worker->outstanding++;if(worker->write>=4)worker->write=0;result=1;}}return result; }

int JobWorker_SendMessage(JobWorker *worker,WorkerJob *job) { int result=0; if(job) result=OS_SendMessage(&worker->queue,(SchedulerWord)(uptr)job,0)!=0; return result; }

void JobWorker_ThreadMain(void) { JobWorker *worker=g_JobWorker; for(;;) {WorkerJob *job; SchedulerWord message;OS_ReceiveMessage(&worker->queue,&message,1);job=(WorkerJob *)(uptr)message;if(job==0)break;Image_ScaleTiled4bpp(job->arguments[0],job->arguments[1],job->arguments[2],job->arguments[3],job->arguments[4],job->arguments[5]);job->done=1;}OS_ExitThread(); }
