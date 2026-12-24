typedef struct { void (*callback)(int, short *); short *status; } InitArguments;

extern short data_020e60e8;
extern int data_020e60f4, data_020e6104;
extern unsigned char data_020e613c[], data_020e67bc[];
extern void MIC_Init(void), PM_Init(void);
extern int PM_GetAmp(int *), PM_GetAmpGain(int *), PM_SetAmp(int), PM_SetAmpGain(int);
extern int OS_IsThreadAvailable(void);
extern void OS_InitThread(void);
extern void OS_CreateThread(void *, void (*)(void *), void *, void *, unsigned int, unsigned int);
extern void OS_WakeupThreadDirect(void *);
extern void Asri_MicOpenThread(void *);

int Asr_OpenMic(void (*callback)(int, short *), short *status)
{
    InitArguments args;
    int result;
    if (!callback || !status)
        return -1;
    if (data_020e60e8)
        return -2;
    data_020e60e8 = 1;
    MIC_Init();
    PM_Init();
    if (PM_GetAmp(&data_020e60f4) == 2) {
        result = -129;
        goto failed;
    }
    args.callback = callback;
    args.status = status;
    if (data_020e60f4 == 1) {
        if (PM_GetAmpGain(&data_020e6104) == 2) {
            result = -129;
            goto failed;
        }
        *status = 0;
    } else {
        if (PM_SetAmp(1) == 2) {
            result = -129;
            goto failed;
        }
        *status = 1;
    }
    if (PM_SetAmpGain(2)) {
        result = -129;
        goto failed;
    }
    if (!OS_IsThreadAvailable())
        OS_InitThread();
    OS_CreateThread(data_020e613c, Asri_MicOpenThread, &args, data_020e67bc, 0x400, 8);
    OS_WakeupThreadDirect(data_020e613c);
    return 0;
failed:
    data_020e60e8 = 0;
    return result;
}
