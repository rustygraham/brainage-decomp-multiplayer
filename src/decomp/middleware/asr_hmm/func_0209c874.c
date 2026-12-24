extern const short data_020c8220[];

short Asri_FixedLog2(unsigned int value)
{
    short exponent;
    if (!value)
        return data_020c8220[0];

    exponent = 0;
    while (value & ~127u) {
        value >>= 1;
        ++exponent;
    }
    return (short)(data_020c8220[(short)value] + exponent * 1024);
}
