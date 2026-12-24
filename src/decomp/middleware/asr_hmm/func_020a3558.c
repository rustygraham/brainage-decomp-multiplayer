typedef struct {
    void (*callback)(int, short *);
    short *status;
} WorkerArguments;

extern short data_020e60e4, data_020e60f0;
extern unsigned int data_020e60f8;
extern unsigned char data_020e61fc[], data_020e6fbc[];
extern int Asri_SetGrammarList(const char *, int);
extern int Asri_SetRecognitionParams(void *);
extern int OS_IsThreadAvailable(void);
extern void OS_InitThread(void);
extern void OS_CreateThread(void *, void (*)(void *), void *, void *, unsigned int, unsigned int);
extern void OS_WakeupThreadDirect(void *);
extern void Asri_RecognitionThread(void *);

int Asr_StartRecognition(const char *labels, int count, void *parameters, short *status, void (*callback)(int, short *))
{
    int result;
    WorkerArguments arguments;
    if (!status || !callback)
        return -1;
    if (!data_020e60e4 || data_020e60f0)
        return -2;
    result = Asri_SetGrammarList(labels, count);
    if (result)
        return result;
    if (parameters)
        result = Asri_SetRecognitionParams(parameters);
    if (result)
        return result;
    arguments.status = status;
    arguments.callback = callback;
    if (!OS_IsThreadAvailable())
        OS_InitThread();
    OS_CreateThread(data_020e61fc, Asri_RecognitionThread, &arguments, data_020e6fbc, 0x800, data_020e60f8);
    OS_WakeupThreadDirect(data_020e61fc);
    return 0;
}
