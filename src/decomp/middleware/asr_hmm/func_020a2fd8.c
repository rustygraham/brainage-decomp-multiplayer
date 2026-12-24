unsigned int Asri_StrLen(const signed char *input)
{
    const signed char *end = input;
    while (*end)
        ++end;
    return end - input;
}
