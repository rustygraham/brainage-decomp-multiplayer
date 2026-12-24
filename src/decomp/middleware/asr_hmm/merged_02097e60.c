#include "bit_buffer.h"

int Asri_HuffEncodeFindCode(const BitBuffer *state, Word key, const BitRecord **result)
{
    int status = (int)0x80070057u;
    int start = 0;
    int end = (int)state->recordCount - 1;
    if (end >= 0) {
        const BitRecord *records = state->records;
        do {
            int index = (start + end) / 2;
            Word current = records[index].key;
            if (current < key)
                start = index + 1;
            else if (current > key)
                end = index - 1;
            else {
                *result = records + index;
                status = 0;
                break;
            }
        } while (start <= end);
    }
    return status;
}

extern void *Asri_MemSet(void *, int, Word);

int Asri_HuffEncodeInit(const BitRecord *records, Word size, void *context, BitBuffer *state)
{
    state->records = records;
    state->recordCount = size >> 3;
    Asri_MemSet(state->buffer, 0, sizeof(state->buffer));
    state->bitCount = 0;
    state->byteIndex = 0;
    state->reserved90 = 0;
    state->context = context;
    state->mask = 1;
    return 0;
}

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
