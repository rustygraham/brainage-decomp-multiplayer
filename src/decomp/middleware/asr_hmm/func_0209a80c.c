extern unsigned char *data_020e553c;
extern void Asri_EngineShutdown(unsigned char *);
extern void Asri_ClearGrammar(void);
extern int Asri_ExportAdaptationStats(unsigned char *, void *);
extern unsigned int Asri_ComputeXorChecksum(const void *, int);

int Asri_ShutdownCore(unsigned int *result)
{
    short length;
    if (!data_020e553c)
        return -2;
    Asri_EngineShutdown(data_020e553c + 0x25c);
    Asri_ClearGrammar();
    length = 0;
    *(int *)(data_020e553c + 0x32030) = 0;
    *(int *)(data_020e553c + 0x31f9c) = 0;
    *(int *)(data_020e553c + 0x258) = 0;
    if (result) {
        unsigned int *output = result + 1;
        length = Asri_ExportAdaptationStats(data_020e553c + 0x25c, output);
        if (length)
            *result = Asri_ComputeXorChecksum(output, length);
        length += 4;
    }
    data_020e553c = 0;
    return length;
}
