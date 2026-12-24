extern unsigned char data_020e6108[];
extern short data_020e60ec;
extern void OS_LockMutex(void *);
extern void OS_UnlockMutex(void *);

void Asri_MicFullCallback(int result, void *argument)
{
    OS_LockMutex(data_020e6108);
    data_020e60ec = 1;
    OS_UnlockMutex(data_020e6108);
}
