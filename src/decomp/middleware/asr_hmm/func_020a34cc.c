#include "sdk/hw_regs.h"
typedef struct {
    void (*callback)(int, short *);
    short *status;
} InitArguments;

extern int OS_IsTickAvailable(void), OS_IsAlarmAvailable(void);
extern void OS_InitTick(void), OS_InitAlarm(void), OS_EnableInterrupts(void);
extern void OS_Sleep(int);

void Asri_MicOpenThread(const InitArguments *args)
{
    void (*callback)(int, short *) = args->callback;
    short *status = args->status;
    int delay = *status ? 500 : 50;
    volatile unsigned short *ime = &REG_IME;
    if (!OS_IsTickAvailable())
        OS_InitTick();
    if (!OS_IsAlarmAvailable())
        OS_InitAlarm();
    (void)*ime;
    *ime = 1;
    OS_EnableInterrupts();
    OS_Sleep(delay);
    *status = 0;
    callback(1, status);
}
