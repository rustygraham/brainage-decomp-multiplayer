typedef unsigned int Word;

extern Word Asri_ComputeXorChecksum(const void *, int);

int Asri_VerifyBlobChecksum(const Word *block, int length)
{
    short bad;
    unsigned int computed;
    if (!length)
        return 0;
    computed = Asri_ComputeXorChecksum(block + 1, length - 4);
    bad = computed != *block;
    return -bad;
}
