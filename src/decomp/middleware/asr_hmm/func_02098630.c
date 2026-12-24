typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

extern Word Asri_U16StrLen(const Half *);

int Asri_G2pPruneCandidates(Half *text, const int *scores, int minimum, int limit)
{
    Word length;
    int count = 0;
    while (((length = Asri_U16StrLen(text)) && count < limit && scores[count] >= minimum) || !count) {
        text += length + 1;
        ++count;
    }
    *text = 0;
    return count;
}
