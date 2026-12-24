#include "bit_buffer.h"

extern int Asri_HuffEncodeFindCode(const BitBuffer *, Word, const BitRecord **);
extern void Asri_HuffEncodeWriteBits(BitBuffer *, const BitRecord *);

int Asri_HuffEncodeSymbol(BitBuffer *state, Word key)
{
    const BitRecord *entry;
    int status = Asri_HuffEncodeFindCode(state, key, &entry);
    if (status >= 0)
        Asri_HuffEncodeWriteBits(state, entry);
    return status;
}
