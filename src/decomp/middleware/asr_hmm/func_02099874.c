typedef struct {
    unsigned char reserved[0x3203c];
    int step;
    short rate;
} RateConfig;

extern RateConfig *data_020e553c;

int Asri_SetEndSilenceParam(short rate)
{
    int scaled;
    if (rate < 100 || rate > 1000)
        return -1;
    scaled = rate * (short)1000;
    data_020e553c->rate = rate;
    data_020e553c->step = scaled / 11025;
    return 0;
}
