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
