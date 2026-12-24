#include "bit_buffer.h"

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
