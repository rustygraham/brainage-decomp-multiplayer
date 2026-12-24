typedef unsigned char Byte;

int Asri_G2pCompareBytes(const Byte *left, const Byte *right, int length)
{
    int index = 0;
    while (index < length) {
        Byte b = *right;
        Byte a = *left;
        if (a < b)
            return -1;
        if (a > b)
            return 1;
        ++index;
        ++left;
        ++right;
    }
    return 0;
}
