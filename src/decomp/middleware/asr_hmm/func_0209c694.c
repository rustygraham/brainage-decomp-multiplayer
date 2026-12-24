extern const char *data_020d2a4c[];
extern int data_020e5540;

int Asri_JpCountPhonemes(void)
{
    int size = 0;
    while (*data_020d2a4c[size])
        ++size;
    data_020e5540 = size;
    return size;
}
