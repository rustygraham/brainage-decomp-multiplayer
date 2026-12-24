typedef unsigned char Byte;
typedef unsigned int Word;

extern int Asri_MemCmp(const void *, const void *, Word);

const Byte *Asri_G2pFindDuplicatePath(const Byte *key, const Byte *table, int count, int stride, int offset)
{
    int i = 0;
    if (count > 0) {
        int position = i;
        const Byte *data = key + 8 + offset;
        do {
            const Byte *entry = table + position;
            Byte length = entry[6];
            const Byte *payload = entry + 8 + offset;
            Word bytes = length * 2;
            if (key[6] == length && Asri_MemCmp(payload, data, bytes) == 0)
                return entry;
            ++i;
            position += stride;
        } while (i < count);
    }
    return 0;
}
