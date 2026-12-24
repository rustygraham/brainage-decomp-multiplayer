typedef struct {
    unsigned char reserved[0x31f90];
    int internalChannels;
    unsigned char reserved2[0xa4];
    int channels;
} ChannelConfig;

extern ChannelConfig *data_020e553c;

int Asri_SetMaxResultsParam(short channels)
{
    if (channels < 1 || channels > 10)
        return -1;
    data_020e553c->internalChannels = channels > 1 ? channels : 2;
    data_020e553c->channels = channels;
    return 0;
}
