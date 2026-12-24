#include "bit_buffer.h"

extern void *Asri_MemSet(void *, int, Word);

void Asri_HuffEncodeReset(BitBuffer *state)
{
    Asri_MemSet(state->buffer, 0, sizeof(state->buffer));
    state->bitCount = 0;
    state->byteIndex = 0;
    state->reserved90 = 0;
    state->mask = 1;
}
