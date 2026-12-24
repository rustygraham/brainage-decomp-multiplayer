typedef struct {
    const char *str;
    unsigned short len;
    unsigned short id;
} ConfigEntry;

typedef struct {
    unsigned char reserved0[0x914];
    ConfigEntry entries[65];
    int entryCount;
} Config;

typedef struct {
    const Config *configuration;
    int mode;
    const unsigned char *format;
    const char **words;
    int wordCount;
    int flag;
    int silence;
    unsigned short value;
} ImportOptions;

typedef struct {
    unsigned char reserved0[0x3d1c];
    unsigned short *ptrsA[600];
    unsigned short *ptrsB[600];
    unsigned char reserved4fdc[0x65c4 - 0x4fdc];
    unsigned char pronBuf[80000];
    unsigned char outTokens[2000];
} ImportState;

extern unsigned int Asri_StrLen(const char *input);
extern int Asri_StrNCmp(const char *left, const char *right, unsigned int count);
extern int Asri_StrCmp(const char *left, const char *right);
extern int Asri_JpKanaToPhonemes(const Config *state, const char *input, int flag, unsigned short *scores, int *found, unsigned int *size);
extern int Asri_G2pLookupWordAscii(const Config *state, const char *text, int flag, unsigned short *buffer, int *found, unsigned int *size);
extern void *Asri_MemCpy(void *output, const void *input, unsigned int bytes);
extern int Asri_U16StrLen(const unsigned short *text);
extern int Asri_GraphAddPronunciation(ImportState *state, const unsigned char *tokens, int length, unsigned short value);

int Asri_CompilePhrasePronunciations(ImportState *state, ImportOptions *options, char *text)
{
    char *end;
    unsigned short **ptrsA;
    int bufUsed;
    int wordCount;
    int ok;
    unsigned short *p;
    char *next;
    int variantCount;
    unsigned short **ptrsB;
    int k;
    unsigned char *outPtr;
    const Config *cfg;
    int more;
    int len;
    int i;
    unsigned int bufSize;
    int found;

    end = text + Asri_StrLen(text);
    bufUsed = 0;
    ptrsA = state->ptrsA;
    wordCount = 0;
    ptrsB = state->ptrsB;

    while (text < end) {
        while (text < end && (*text == ' ' || *text == '\t' || *text == '_'))
            ++text;
        if (text == end)
            break;
        if (wordCount == 600)
            return -1;

        next = text;
        while (next < end && *next != ' ' && *next != '\t' && *next != '_') {
            next += (options->mode == 1 && (*next & 0x80)) ? 2 : 1;
        }
        if (next != end) {
            *next++ = 0;
            while (next < end && (*next == ' ' || *next == '\t' || *next == '_'))
                ++next;
        }

        if (Asri_StrLen(text) > 128 || (options->mode != 1 && Asri_StrLen(text) > 32))
            return -1;

        ptrsA[wordCount] = (unsigned short *)(state->pronBuf + bufUsed);
        bufSize = 80000 - bufUsed;

        if (*text == '#') {
            unsigned short *dst = ptrsA[wordCount];
            cfg = options->configuration;
            ++text;
            len = Asri_StrLen(text);
            if (cfg->entryCount != 0) {
                int written = 0;
                ok = 1;
                while (*text != 0) {
                    if (bufSize < 6)
                        return -1;
                    for (k = 0; k < cfg->entryCount && cfg->entries[k].len > len; ++k)
                        ;
                    while (k < cfg->entryCount) {
                        if (Asri_StrNCmp(text, cfg->entries[k].str, cfg->entries[k].len) == 0) {
                            *dst++ = cfg->entries[k].id;
                            written += 2;
                            bufSize -= 2;
                            text += cfg->entries[k].len;
                            len -= cfg->entries[k].len;
                            break;
                        }
                        ++k;
                    }
                    if (k == cfg->entryCount) {
                        ok = 0;
                        break;
                    }
                }
                if (*text != 0) {
                    ok = 0;
                } else {
                    dst[0] = 0;
                    dst[1] = 0;
                    bufSize = written + 4;
                }
            } else {
                ok = 0;
            }
        } else if (options->words != 0) {
            unsigned short *dst;
            int idx = options->wordCount - 1;
            if (options->wordCount != 0) {
                do {
                    if (Asri_StrCmp(text, options->words[idx]) == 0)
                        break;
                } while (idx--);
            }
            if (idx == -1)
                return -1;
            if (bufSize < 6)
                return -1;
            dst = ptrsA[wordCount];
            dst[0] = idx + 1;
            ok = 1;
            dst[1] = 0;
            dst[2] = 0;
            bufSize = 6;
        } else {
            if (options->mode == 1) {
                ok = (signed char)Asri_JpKanaToPhonemes(options->configuration, text, options->flag, ptrsA[wordCount], &found, &bufSize);
            } else {
                ok = (signed char)Asri_G2pLookupWordAscii(options->configuration, text, options->flag, ptrsA[wordCount], &found, &bufSize);
            }
        }

        if (ok) {
            ++wordCount;
            bufUsed += bufSize;
        } else {
            return -1;
        }
        text = next;
    }

    Asri_MemCpy(ptrsB, ptrsA, wordCount * sizeof(unsigned short *));
    variantCount = 0;
    state->outTokens[0] = options->silence;
    more = 1;

    do {
        outPtr = &state->outTokens[1];

        for (i = 0; i < wordCount; ++i) {
            int n;
            p = ptrsB[i];
            n = Asri_U16StrLen(p);
            while (n--) {
                if (options->format != 0 && options->words == 0) {
                    *outPtr++ = options->format[*p++ & 0xff];
                } else {
                    *outPtr++ = (*p++ & 0xff) - 1;
                }
            }
        }

        *outPtr++ = options->silence;
        if (Asri_GraphAddPronunciation(state, state->outTokens, outPtr - state->outTokens, options->value) != 0)
            return -1;
        ++variantCount;
        if (variantCount == options->flag)
            break;

        for (i = 0; i < wordCount; ++i) {
            ptrsB[i] = ptrsB[i] + Asri_U16StrLen(ptrsB[i]) + 1;
            if (*ptrsB[i] != 0)
                break;
            if (i == wordCount - 1) {
                more = 0;
                break;
            }
            ptrsB[i] = ptrsA[i];
        }
    } while (more);

    return 0;
}
