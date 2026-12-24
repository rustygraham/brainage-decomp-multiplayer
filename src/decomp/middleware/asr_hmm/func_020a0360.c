void Asri_ComputeDeltaCepstra(unsigned char *context, int index, int column)
{
    short *feature = (short *)(context + 0x523c + index * 72) + column;
    short *right_one = (short *)(context + 0x523c + ((index + 28) % 29) * 72) + column;
    short *left_one = (short *)(context + 0x523c + ((index + 26) % 29) * 72) + column;
    short *left_two = (short *)(context + 0x523c + ((index + 25) % 29) * 72) + column;
    short *output = (short *)(context + 0x5254 + ((index + 27) % 29) * 72) + column;
    int remaining = 12;
    while (remaining-- != 0) {
        int a = *left_two++ * 2;
        int b = *left_one++;
        int c = *right_one++;
        int d = *feature++ * 2;
        int delta = d + (c - (a + b));
        *output++ = (delta >> 3) + (delta >> 4) + (delta >> 6);
    }
}
