extern unsigned char *data_020e553c;
extern int Asri_ResetSessionCounters(void);

int Asri_StartSession(void)
{
    if (!data_020e553c)
        return -2;
    *(int *)(data_020e553c + 0x32010) = 0;
    return Asri_ResetSessionCounters();
}
