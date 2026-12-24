typedef unsigned char Byte;
typedef unsigned int Word;

extern int Asri_G2pCompareBytes(const Byte *, const Byte *, int);

const Word *Asri_G2pDictBinarySearch(const Byte *key, int length, const Word *offsets, int count, const Byte *records)
{
    int comparison;
    int middle;
    do {
        if (!count)
            return 0;
        middle = count / 2;
        comparison = Asri_G2pCompareBytes(key, records + offsets[middle], length);
        if (comparison) {
            if (comparison > 0) {
                int skipped = middle + 1;
                count -= skipped;
                offsets += skipped;
            } else {
                count = middle;
            }
        }
    } while (comparison);
    return offsets + middle;
}
