#include "bit_buffer.h"

void Asri_HuffEncodeFinish(BitBuffer *state, Byte **buffer, Word *count)
{
    *buffer = state->buffer;
    *count = state->bitCount;
    state->bitCount = 0;
    state->byteIndex = 0;
    state->reserved90 = 0;
    state->mask = 1;
}
