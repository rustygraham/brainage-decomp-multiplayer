typedef unsigned int Word;

extern int Asri_G2pGetCharIndex(const void *, Word);

int Asri_G2pIsValidChar(const void *index, Word code)
{
    return Asri_G2pGetCharIndex(index, code) != -1;
}
