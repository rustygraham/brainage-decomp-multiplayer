typedef struct {
    unsigned char reserved[0x32018];
    int value;
    int unused;
    int scaled;
    int unused2;
    int step;
} DspConfig;

extern DspConfig *data_020e553c;

int Asri_SetMaxSpeechParam(short value)
{
    int product;
    if (value < 0 || value > 10000)
        return -1;
    data_020e553c->value = value;
    product = value * (short)11025;
    data_020e553c->scaled = (product / 128) / 100;
    data_020e553c->step = (product / 100) / 2546;
    return 0;
}
