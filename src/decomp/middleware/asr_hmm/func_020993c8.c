typedef unsigned short Half;
typedef unsigned int Word;

Word Asri_G2pStrLen(const Half *text)
{
    Half current = *text++;
    Word length = 0;
    while (current) {
        current = *text++;
        ++length;
    }
    return length;
}
