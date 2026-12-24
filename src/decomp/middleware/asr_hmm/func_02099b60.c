extern unsigned char *data_020e553c;
extern void Asri_ClearGrammar(void);
extern void Asri_MarkGraphDirty(void *);
extern int Asri_ValidateGrammarList(const char *, short *);
extern int Asri_Atoi(const char *);
extern int Asri_BuildGrammarGraph(void *, int, const char **, const short *, int);

int Asri_SetGrammarList(const char *text, int count)
{
    short index;
    char number[6];
    int result;

    if (!data_020e553c)
        return -2;
    if (!text)
        return -(short)(*(int *)(data_020e553c + 0x258) == 0);
    Asri_ClearGrammar();
    Asri_MarkGraphDirty(data_020e553c + 0x25c);
    *(int *)(data_020e553c + 0x32030) = 0;
    index = 0;
    {
        int status = Asri_ValidateGrammarList(text, &index);
        if (status)
            return status;
    }
    if (index != count)
        return -1;
    if (count > 100)
        return -3;

    result = -5;
    for (index = 0; index < count; ++index) {
        const char *cursor = text;
        char *digit = number;
        while (*cursor && *cursor != ':')
            *digit++ = *cursor++;
        if (*cursor != ':')
            goto finish;
        *digit = 0;
        ((short *)(data_020e553c + 0x190))[index] = Asri_Atoi(number);
        if (!((short *)(data_020e553c + 0x190))[index] || ((short *)(data_020e553c + 0x190))[index] > 9999)
            goto finish;
        text = cursor + 1;
        ((const char **)data_020e553c)[index] = text;
        if (cursor[1] != 0) {
            do {
                ++text;
            } while (*text);
        }
        ++text;
    }
    *(int *)(data_020e553c + 0x258) = count;
    result = -6;
    if (!Asri_BuildGrammarGraph(data_020e553c + 0x25c, 0, (const char **)data_020e553c,
                    (const short *)(data_020e553c + 0x190), *(int *)(data_020e553c + 0x258)))
        result = 0;
finish:
    if (result)
        Asri_ClearGrammar();
    return result;
}
