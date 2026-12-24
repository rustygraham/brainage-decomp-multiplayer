typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

extern int Asri_U16ListCount(const Half *);

int Asri_G2pNormalizeScores(const Half *text, Word *scores, void *unused)
{
    Word first = scores[0];
    int count = Asri_U16ListCount(text);
    int i = 0;
    if (count > 0) {
        first += (Word)-0x377;
        do {
            scores[i] -= first;
            ++i;
        } while (i < count);
    }
    return 1;
}
