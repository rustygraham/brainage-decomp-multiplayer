extern short data_020e60e8;
extern int data_020e60f4, data_020e6104;
extern int PM_SetAmp(int);
extern int PM_SetAmpGain(int);

int Asr_CloseMic(void)
{
    if (!data_020e60e8)
        return -2;
    data_020e60e8 = 0;
    if (!data_020e60f4) {
        if (PM_SetAmp(0) == 2)
            return -129;
    } else if (data_020e6104 != 2) {
        if (PM_SetAmpGain(data_020e6104) == 2)
            return -129;
    }
    return 0;
}
