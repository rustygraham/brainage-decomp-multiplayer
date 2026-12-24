#include "bit_buffer.h"

Word Asri_U16StrLen(const Half *text)
{
    Word length = 0;
    while (*text) {
        ++text;
        ++length;
    }
    return length;
}
