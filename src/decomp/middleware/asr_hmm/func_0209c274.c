typedef unsigned int Size;

typedef struct {
    int firstCount;
    int secondCount;
    const char **first;
    const char **second;
} RecognitionTables;

extern RecognitionTables data_020e5544;
extern Size Asri_StrLen(const char *);
extern int Asri_StrNCmp(const char *, const char *, Size);
extern void *Asri_MemCpy(void *, const void *, Size);

int Asri_JpEucToPhonemeStr(const char *input, char *output)
{
    int used = 0;
    int length;
    int offset;
    *output = 0;
    length = Asri_StrLen(input);
    for (offset = 0; offset < length; offset += 2) {
        int index;
        for (index = 0; index < data_020e5544.secondCount; ++index) {
            if (Asri_StrNCmp(input + offset, data_020e5544.second[index], 4) == 0)
                break;
        }
        if (index < data_020e5544.secondCount) {
            int size = Asri_StrLen(data_020e5544.second[index] + 5);
            if (used + size + 2 < 0x140) {
                Asri_MemCpy(output, data_020e5544.second[index] + 5, size);
                output[size] = ' ';
                used += size + 1;
                output[size + 1] = 0;
                output += size + 1;
            } else {
                return 0;
            }
            offset += 2;
        } else {
            for (index = 0; index < data_020e5544.firstCount; ++index) {
                if (Asri_StrNCmp(input + offset, data_020e5544.first[index], 2) == 0)
                    break;
            }
            if (index < data_020e5544.firstCount) {
                int size = Asri_StrLen(data_020e5544.first[index] + 3);
                if (used + size + 2 < 0x140) {
                    Asri_MemCpy(output, data_020e5544.first[index] + 3, size);
                    output[size] = ' ';
                    used += size + 1;
                    output[size + 1] = 0;
                    output += size + 1;
                } else {
                    return 0;
                }
                if (index > 72 && offset == 0)
                    return 0;
            } else {
                return 0;
            }
        }
    }
    return 1;
}

