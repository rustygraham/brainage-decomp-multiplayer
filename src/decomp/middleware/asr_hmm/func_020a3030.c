signed char *Asri_StrCat(signed char *output, const signed char *input)
{
    signed char *start = output;
    while (*output)
        ++output;
    while ((*output++ = *input++) != 0)
        ;
    return start;
}
