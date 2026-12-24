typedef struct {
    unsigned char reserved[0x3201c];
    int value;
    unsigned char gap[4];
    int scaled;
} ScaleConfig;

extern ScaleConfig *data_020e553c;

int Asri_SetMaxSilenceParam(short value)
{
    ScaleConfig *config;
    if (value < 0 || value > 10000)
        return -1;
    data_020e553c->value = value;
    config = data_020e553c;
    config->scaled = (config->value * 11025 / 128) / 100;
    return 0;
}
