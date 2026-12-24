extern int _s32_div_f(int, int);
extern void *Asri_MemCpy(void *, const void *, unsigned int);

int Asri_ExportAdaptationStats(unsigned char *work, void *result)
{
    int i;
    if (!*(int *)(work + 0xfbd4))
        return 0;
    for (i = 0; i < 12; ++i) {
        int *secondary;
        ((int *)(work + 0xfb3c))[i] = _s32_div_f(((int *)(work + 0xfb3c))[i], *(int *)(work + 0xfbd4)) * 700;
        secondary = *(int **)(work + 0xfb9c);
        secondary[i] = _s32_div_f(secondary[i], *(int *)(work + 0xfbd4)) * 700;
    }
    Asri_MemCpy(result, work + 0xfb3c, 0x60);
    return 0x60;
}
