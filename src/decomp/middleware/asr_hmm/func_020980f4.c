#include "bit_buffer.h"

Word Asri_G2pGetFormatId(const Word *const *entry)
{
    if (entry)
        return **entry;
    return 0;
}
