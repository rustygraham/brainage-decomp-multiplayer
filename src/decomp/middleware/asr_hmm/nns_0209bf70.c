typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 flags[0x640];
    u16 entries[1];
} WorkBuf;

extern u32 Asri_StrLen(const s8 *input);
extern int Asri_JpIsVoicelessLeft(int letter);
extern int Asri_JpIsVoicelessRight(int letter);
extern s8 *Asri_StrCpy(s8 *output, const s8 *input);
extern int Asri_JpStrToPhonemeIds(const s8 *text, u16 *entries, int *capacity);
extern void Asri_JpStripDevoicedMarkers(s8 *text);
extern void Asri_JpAppendPhonemeSeq(const u16 *source, u16 *target, const int *count, int *length);

int Asri_JpGenerateDevoicedVariant(WorkBuf *work, s8 *str, u16 *entries, int *pCap) {
    int cap = *pCap;
    int i, j, prio, k, count;
    int len = (int)Asri_StrLen(str) - 1;
    s8 *copy;

    for (i = 2; i < len; i++) {
        int val = 0;
        if (str[i] == 'i' || str[i] == 'u') {
            int left = (Asri_JpIsVoicelessLeft(str[i - 2]) == 1) ? 1 : 0;
            int right = (i == len - 1) ? 1 : ((Asri_JpIsVoicelessRight(str[i + 2]) == 1) ? 1 : 0);
            if (left * right) {
                val = 3;
            }
        }
        work->flags[i] = (u8)val;
    }

    while (1) {
        count = 0;
        for (j = 2; j < len; j++) {
            if (work->flags[j] != 0) {
                count++;
            }
        }
        if (count <= 1) {
            break;
        }
        for (prio = 1; prio <= 3; prio++) {
            for (k = 2; k < len; k++) {
                if (prio == work->flags[k]) {
                    work->flags[k] = 0;
                    count--;
                    if (count <= 1) {
                        break;
                    }
                }
            }
            if (count <= 1) {
                break;
            }
        }
    }

    if (count == 0) {
        return 1;
    }

    if (count > 0) {
        copy = str + 0x140;
        Asri_StrCpy(copy, str);
        for (i = 2; i < len; i++) {
            u8 f = work->flags[i];
            if (f != 0) {
                switch (f) {
                case 1:
                    copy[i] = 'o';
                    break;
                case 2:
                    copy[i] = 'e';
                    break;
                case 3:
                    copy[i] = ' ';
                    break;
                }
            }
        }
        if (count == 1) {
            Asri_JpStrToPhonemeIds(str, entries, pCap);
            Asri_JpStripDevoicedMarkers(copy);
            Asri_JpStrToPhonemeIds(copy, work->entries, &cap);
            Asri_JpAppendPhonemeSeq(work->entries, entries, &cap, pCap);
            return 2;
        }
    }

    return 1;
}

void Asri_JpPostProcessStub(void *a, void *b, void *c, void *d) {
    (void)a; (void)b; (void)c; (void)d;
}
