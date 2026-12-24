extern int _s32_div_f(int, int);

void Asri_UpdateChannelMean(unsigned char *work)
{
    int i;
    if (*(int *)(work + 0xfbd4)) {
        for (i = 0; i < 12; ++i) {
            int *secondary = *(int **)(work + 0xfb9c);
            ((int *)(work + 0xfba0))[i] = _s32_div_f(((int *)(work + 0xfb3c))[i] - secondary[i],
                                                       *(int *)(work + 0xfbd4));
        }
    }
    if (*(int *)(work + 0xfbd4) > 1400) {
        for (i = 0; i < 12; ++i) {
            int *secondary;
            ((int *)(work + 0xfb3c))[i] = _s32_div_f(((int *)(work + 0xfb3c))[i], *(int *)(work + 0xfbd4)) * 700;
            secondary = *(int **)(work + 0xfb9c);
            secondary[i] = _s32_div_f(secondary[i], *(int *)(work + 0xfbd4)) * 700;
        }
        *(int *)(work + 0xfbd4) = 700;
    }
}
