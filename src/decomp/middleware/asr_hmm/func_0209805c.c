#include "bit_buffer.h"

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
