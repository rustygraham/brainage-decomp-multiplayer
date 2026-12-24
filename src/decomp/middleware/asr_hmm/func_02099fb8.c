extern unsigned char *data_020e553c;

short Asri_GetResultScore(short index)
{
    int score;
    unsigned char *work = data_020e553c;
    if (!work)
        return -32000;
    if (index < 1 || index > *(int *)(work + 0x31f9c))
        return -32000;
    score = ((int *)(work + 0x31fa0))[index - 1] >> 4;
    if (score > 32767)
        score = 32767;
    else if (score < -30000)
        score = -30000;
    return (short)score;
}
