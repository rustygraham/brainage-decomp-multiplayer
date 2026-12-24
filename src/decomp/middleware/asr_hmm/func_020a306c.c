signed char *Asri_StrCpy(signed char *output, const signed char *input)
{
    signed char *start = output;
    while ((*output++ = *input++) != 0)
        ;
    return start;
}
