extern unsigned char *data_020e553c;
extern int Asri_EngineResetUtterance(unsigned char *);

void Asri_ResetUtteranceState(void)
{
    Asri_EngineResetUtterance(data_020e553c + 0x25c);
    *(int *)(data_020e553c + 0x3202c) = 0;
    *(int *)(data_020e553c + 0x32030) = 138;
    *(int *)(data_020e553c + 0x32008) = 0;
    *(int *)(data_020e553c + 0x3200c) = 0;
    *(int *)(data_020e553c + 0x32014) = 0;
}

