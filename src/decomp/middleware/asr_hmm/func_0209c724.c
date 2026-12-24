extern int Asri_StrLen(const char *);
extern int Asri_StrNCmp(const char *, const char *, int);
extern void Asri_StrRemoveCharAt(char *, int);
extern const char data_020d2ac4[];

void Asri_JpStripDevoicedMarkers(char *text)
{
    int index;
    int length = Asri_StrLen(text);
    for (index = 2; index < length; ++index) {
        if (Asri_StrNCmp(text + index, data_020d2ac4, 2) == 0) {
            Asri_StrRemoveCharAt(text, index);
            Asri_StrRemoveCharAt(text, index);
            length -= 2;
        }
    }
}
