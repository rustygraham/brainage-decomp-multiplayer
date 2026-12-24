extern int Asri_StrLen(const char *);

void Asri_JpExpandLongVowels(char *text)
{
    int length = Asri_StrLen(text);
    int i;
    for (i = 0; i < length; ++i) {
        if (text[i] == '-' && i > 1)
            text[i] = text[i - 2];
    }
}
