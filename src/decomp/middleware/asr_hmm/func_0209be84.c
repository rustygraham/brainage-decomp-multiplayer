extern void Asri_SjisToEucJp(const void *, void *);
extern int Asri_JpEucToPhonemeStr(const char *, char *);
extern void Asri_JpExpandLongVowels(char *);
extern int Asri_JpStrToPhonemeIds(const char *, unsigned short *, int *);
extern int Asri_JpPhonemeIdsToStr(unsigned short *, char *, int *);
extern int Asri_StrCmp(const char *, const char *);
extern int Asri_JpGenerateDevoicedVariant(char *, char *, void *, int *);
extern void Asri_JpPostProcessStub(char *, int, void *, int);

int Asri_JpKanaToPhonemes(char *state, const void *input, int unused, unsigned short *scores, int *written, int *count)
{
    int result;
    char *second = state + 0x280;
    Asri_SjisToEucJp(input, state + 0x946);
    result = Asri_JpEucToPhonemeStr(state + 0x946, state + 0x140);
    if (result) {
        Asri_JpExpandLongVowels(state + 0x140);
        result = Asri_JpStrToPhonemeIds(state + 0x140, scores, count);
    }
    *written = 1;
    Asri_JpPhonemeIdsToStr(scores, second, count);
    if (Asri_StrCmp(state + 0x140, second))
        result = 0;
    *written = Asri_JpGenerateDevoicedVariant(state, state + 0x140, scores, count);
    Asri_JpPostProcessStub(state + 0x140, *written, scores, *count);
    return result;
}



