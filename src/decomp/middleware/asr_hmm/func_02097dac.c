typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    const Half *tree;
    Word treeWords;
    const Byte *stream;
    Word inclusiveLimit;
    Byte mask;
    Word bitIndex;
    Word byteIndex;
} DecodeState;

void Asri_HuffDecodeSeekBit(DecodeState *state, Word bitIndex)
{
    Word bit = bitIndex & 7;
    state->bitIndex = bitIndex;
    state->byteIndex = bitIndex >> 3;
    state->mask = 1u << bit;
}
