extern int Asri_ValidateGrammarWord(const unsigned char *);

int Asri_ValidateGrammarList(const char *text, short *count)
{
    int n;
    if (count)
        *count = 0;
    if (!text)
        return -1;
    n = 0;
    do {
        const char *cursor;
        int prefix;
        int status;
        if (text[0] == 'E' && text[1] == 'N' && text[2] == 'D' && text[3] == 0)
            break;
        if (n == 100)
            return -3;
        cursor = text;
        prefix = 0;
        while (*cursor && *cursor != ':') {
            ++prefix;
            ++cursor;
            if (prefix > 134)
                return -5;
        }
        if (*cursor != ':')
            return -5;
        status = Asri_ValidateGrammarWord((const unsigned char *)(cursor + 1));
        if (status)
            return (short)status;
        text = cursor + 1;
        if (cursor[1]) {
            do {
                ++text;
            } while (*text);
        }
        ++n;
        ++text;
    } while (n <= 100);
    if (count)
        *count = n;
    return 0;
}
