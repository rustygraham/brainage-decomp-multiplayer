typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    Word reserved[9];
    Half maximum;
    const short *entries;
} CharacterIndex;

int Asri_G2pGetCharIndex(const CharacterIndex *index, Word code)
{
    if (code > index->maximum)
        return -1;
    return index->entries[code];
}
