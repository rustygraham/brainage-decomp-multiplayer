typedef unsigned int Size;
typedef unsigned short Half;

extern Size Asri_StrLen(const char *);
extern int Asri_StrNCmp(const char *, const char *, Size);
extern const char *data_020d2a4c[];
extern int data_020e5540;

int Asri_JpStrToPhonemeIds(const char *text, Half *entries, int *capacity)
{
    Size offset;
    int id;
    int count = 0;
    int valid = 1;
    offset = count;
    while (offset < Asri_StrLen(text)) {
        for (id = data_020e5540 - 1; id >= 0; --id) {
            if (Asri_StrNCmp(text + offset, data_020d2a4c[id],
                              Asri_StrLen(data_020d2a4c[id])) == 0)
                break;
        }
        if (id < 0) {
            valid = 0;
            break;
        }
        offset += Asri_StrLen(data_020d2a4c[id]) + 1;
        entries[count++] = id;
        if (count >= *capacity) {
            valid = 0;
            break;
        }
    }
    entries[count] = 0;
    entries[count + 1] = 0;
    *capacity = count + 2;
    return valid;
}

