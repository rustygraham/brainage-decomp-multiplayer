extern unsigned char *data_020e553c;

short Asri_GetResultWordId(short index)
{
    unsigned char *work = data_020e553c;
    if (!work)
        return -2;
    if (index < 1 || index > *(int *)(work + 0x31f9c))
        return -2;
    return ((short *)(work + 0x31ff0))[(short)(index - 1)];
}
