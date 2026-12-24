#include "bit_buffer.h"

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
