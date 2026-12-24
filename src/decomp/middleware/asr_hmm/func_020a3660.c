extern short data_020e60e4, data_020e60f0;
extern int Asri_ShutdownCore(unsigned int *);

int Asr_FinalizeEngine(unsigned int *result)
{
    if (!data_020e60e4 || data_020e60f0)
        return -2;
    data_020e60e4 = 0;
    return Asri_ShutdownCore(result);
}
