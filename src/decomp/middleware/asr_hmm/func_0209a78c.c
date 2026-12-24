extern unsigned char *data_020e553c;

int Asri_ResetSessionCounters(void)
{
    if (!*(signed char *)(data_020e553c + 0x6b97))
        return -2;
    *(int *)(data_020e553c + 0x3202c) = 0;
    *(int *)(data_020e553c + 0x32034) = 1;
    *(int *)(data_020e553c + 0x32030) = 636;
    *(int *)(data_020e553c + 0x32008) = 0;
    *(int *)(data_020e553c + 0x3200c) = 0;
    *(int *)(data_020e553c + 0x32014) = 0;
    *(int *)(data_020e553c + 0x31f9c) = 0;
    return 0;
}
