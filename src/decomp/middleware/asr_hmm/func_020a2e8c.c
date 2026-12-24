int Asri_Atoi(const signed char *input)
{
    unsigned int value = 0;
    while (*input >= '0' && *input <= '9') {
        value = value * 10 + (*input - '0');
        ++input;
    }
    return value;
}
