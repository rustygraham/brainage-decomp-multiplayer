#include "recognition_mic.h"
#include "portable_types.h"
#include "sdk/hw_regs.h"

typedef struct {
    void (*callback)(int, short *);
    short *status;
} WorkerArguments;

typedef struct {
    short code;
    short labels[10];
    short scores[10];
} RecognitionResult;

extern unsigned int data_020e6100, data_020e60fc;
extern unsigned short data_020e60e0;
extern short data_020e60ec, data_020e60f0;
extern unsigned char data_020e6108[];
extern short data_020e62bc[];
extern MicSettings data_020e6120;
extern int OS_IsAlarmAvailable(void), OS_IsTickAvailable(void);
extern void OS_InitAlarm(void), OS_InitTick(void), OS_EnableInterrupts(void);
extern void OS_InitMutex(void *);
extern void Asri_MicFullCallback(int, void *);
extern int MIC_AdjustAutoSampling(const MicSettings *), MIC_StopAutoSampling(void);
extern int Asri_StartSession(void), Asri_MicReadChunk(void);
extern int Asri_ProcessAudioSamples(const short *, int);
extern short Asri_GetResultWordId(short), Asri_GetResultScore(short);
extern void OS_Sleep(int);

void Asri_RecognitionThread(const WorkerArguments *args)
{
    int result;
    void (*callback)(int, short *) = args->callback;
    short *status = args->status;
    int event;
    volatile unsigned short *ime = &REG_IME;

    data_020e60e0 = 0;
    if (!data_020e6100) {
        *status = -129;
        event = 3;
        goto finish;
    }
    if (!OS_IsAlarmAvailable()) {
        if (!OS_IsTickAvailable())
            OS_InitTick();
        OS_InitAlarm();
    }
    (void)*ime;
    *ime = 1;
    OS_EnableInterrupts();
    OS_InitMutex(data_020e6108);
    data_020e60ec = 0;
    data_020e60fc = data_020e6100;
    data_020e6120.mode = 5;
    data_020e6120.buffer = (void *)(uptr)data_020e6100;
    data_020e6120.size = 0x6400;
    data_020e6120.period = 0xbdf;
    data_020e6120.repeat = 1;
    data_020e6120.full_callback = Asri_MicFullCallback;
    if (MIC_AdjustAutoSampling(&data_020e6120)) {
        *status = -129;
        event = 3;
        goto finish;
    }
    {
        int begin = Asri_StartSession();
        if (begin) {
            *status = begin;
            event = 3;
            goto finish;
        }
    }
    data_020e60f0 = 1;
    result = 0;
    do {
        int fresh = Asri_MicReadChunk();
        if (!data_020e60f0) {
            result = Asri_ProcessAudioSamples(data_020e62bc, 0);
            break;
        }
        if (fresh) {
            result = Asri_ProcessAudioSamples(data_020e62bc, 128);
            if (result == 128) {
                if (!(unsigned short)data_020e60e0) {
                    data_020e60e0 = 1;
                    *status = 0;
                    callback(4, status);
                }
                result = 0;
            }
            if (result)
                break;
            OS_Sleep(2);
        } else {
            OS_Sleep(12);
        }
    } while (!result);
    if (MIC_StopAutoSampling()) {
        *status = -129;
        event = 3;
        goto finish;
    }
    *status = result;
    if (result > 0) {
        RecognitionResult *report = (RecognitionResult *)status;
        int i;
        for (i = 0; i < 10; ++i) {
            report->labels[i] = Asri_GetResultWordId((short)(i + 1));
            report->scores[i] = Asri_GetResultScore((short)(i + 1));
        }
        if (status[1] == -1) {
            *status = -7;
            event = 3;
        } else {
            event = 2;
        }
    } else {
        event = 3;
    }
finish:
    callback(event, status);
    data_020e60f0 = 0;
}
