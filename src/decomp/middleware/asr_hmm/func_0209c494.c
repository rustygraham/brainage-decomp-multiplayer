typedef unsigned short Half;
extern const char *data_020d2a4c[];
extern const char data_020d2ac0[];
extern int data_020e5540;
extern char *Asri_StrCat(char *, const char *);

int Asri_JpPhonemeIdsToStr(Half *entries, char *text, int *count)
{
    int i = 0;
    int valid = 1;
    *text = 0;
    while (entries[i]) {
        if (entries[i] >= data_020e5540) {
            valid = 0;
            entries[i] = 0;
            entries[i + 1] = 0;
            *count = i + 2;
            break;
        }
        Asri_StrCat(text, data_020d2a4c[entries[i]]);
        Asri_StrCat(text, data_020d2ac0);
        ++i;
    }
    return valid;
}
