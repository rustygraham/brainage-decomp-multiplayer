#include "scheduler_masks.h"
typedef struct MessageQueue { SchedulerHalf send_mask,receive_mask; SchedulerWord *buffer; int capacity,first,count; } MessageQueue;
#ifndef NON_MATCHING
typedef char MessageQueueSize[sizeof(MessageQueue)==20?1:-1];
#endif
