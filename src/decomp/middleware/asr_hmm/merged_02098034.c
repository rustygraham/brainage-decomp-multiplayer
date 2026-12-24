#include "bit_buffer.h"

extern int Asri_G2pLookupWord(void *, const Half *, Word, void *, Word *, Word *);

int Asri_G2pLookupWordAscii(void *state, const signed char *text, Word count, void *buffer, Word *found, Word *size)
{
    Half converted[34];
    Word index = 0;
    while (text[index]) {
        converted[index] = (Byte)text[index];
        ++index;
    }
    converted[index] = 0;
    return Asri_G2pLookupWord(state, converted, count, buffer, found, size);
}

Word Asri_G2pGetFormatId(const Word *const *entry)
{
    if (entry)
        return **entry;
    return 0;
}

extern Word Asri_U16StrLen(const Half *);

Word Asri_U16ListByteSize(const Half *text)
{
    Word total = 0;
    Word length = Asri_U16StrLen(text);
    while (length) {
        text = (const Half *)((const Byte *)(text + length) + 2);
        total += (length + 1) * sizeof(Half);
        length = Asri_U16StrLen(text);
    }
    return total + sizeof(Half);
}

extern Word Asri_U16StrLen(const Half *);

Word Asri_U16ListCount(const Half *text)
{
    Word count = 0;
    while (*text) {
        text += Asri_U16StrLen(text) + 1;
        ++count;
    }
    return count;
}

Word Asri_U16StrLen(const Half *text)
{
    Word length = 0;
    while (*text) {
        ++text;
        ++length;
    }
    return length;
}
