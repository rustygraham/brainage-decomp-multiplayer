typedef unsigned short Half;

void Asri_JpAppendPhonemeSeq(const Half *source, Half *target, const int *count, int *length)
{
    int i;
    int index = *length - 1;
    for (i = 0; i < *count; ++i) {
        target[index] = source[i];
        ++index;
    }
    *length = index;
}
