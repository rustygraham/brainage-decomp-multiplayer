extern unsigned char *data_020e553c;
extern void Asri_FinalizeUtterance(void);
extern int Asri_FeedAudioBuffer(const short *, int);

int Asri_ProcessAudioSamples(const short *samples, int count)
{
    if (!data_020e553c)
        return -2;
    if (!samples)
        return -2;
    if (!count) {
        int written;
        Asri_FinalizeUtterance();
        written = *(int *)(data_020e553c + 0x31f9c);
        return (short)(written ? written : -7);
    }
    return Asri_FeedAudioBuffer(samples, count);
}
