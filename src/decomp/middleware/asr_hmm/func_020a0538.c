void Asri_ApplyChannelMeanShift(unsigned char *context)
{
    int rows = *(int *)(context + 0x448);
    int slot = 12;
    short *row = *(short **)(context + 0x43c);
    short correction[12];
    while (slot--) {
        int pair0 = slot >= 1 && slot <= 2 ? 7 : 0;
        int first = slot >= 0 && slot <= 0 ? 4 : 0;
        int group0 = slot >= 3 && slot <= 11 ? 8 : 0;
        int middle = slot >= 12 && slot <= 12 ? 5 : 0;
        int pair1 = slot >= 13 && slot <= 14 ? 8 : 0;
        int group1 = slot >= 15 && slot <= 23 ? 9 : 0;
        int last = slot >= 24 && slot <= 24 ? 6 : 0;
        int pair2 = slot >= 25 && slot <= 26 ? 9 : 0;
        int group2 = slot >= 27 && slot <= 35 ? 10 : 0;
        int scale = group0 + (first + pair0) + middle + pair1 + group1 + last + pair2 + group2;
        correction[slot] = (int)((unsigned int)((const int *)(context + 0xfba0))[slot] * 10) >> (11 - scale);
    }
    for (slot = rows; slot--;) {
        int i = 12;
        const short *value = correction;
        while (i--) {
            short *out = row;
            int sum = *row++ + *value++;
            *out = sum;
        }
        row += 24;
    }
}
