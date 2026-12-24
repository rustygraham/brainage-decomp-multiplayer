const signed char *Asri_StrChr(const signed char *input, int value)
{
    if (*input) {
        signed char key = value;
        do {
            if (*input == key)
                break;
            ++input;
        } while (*input);
    }
    return *input ? input : 0;
}
