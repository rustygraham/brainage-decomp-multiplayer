void Asri_ApplyPreEmphasis(unsigned char *context, int count)
{
    short *input = (short *)(context + 0x5a64);
    int *output = (int *)(context + 0x5f5c);
    short *sample = input + count;
    int *feature = output + count;
    short final = input[count];
    while (--count != 0) {
        int current = *sample * 256;
        int previous = (sample[-1] * 64225) >> 8;
        --sample;
        *feature-- = current - previous;
    }
    *feature = *sample * 256 - ((*(short *)(context + 0x5a64) * 64225) >> 8);
    *(short *)(context + 0x5a64) = final;
}
