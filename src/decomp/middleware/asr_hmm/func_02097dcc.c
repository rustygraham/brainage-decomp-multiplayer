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

int Asri_HuffDecodeInit(const Half *tree, Word size, const Byte *stream, Word limit, DecodeState *state)
{
    state->tree = tree;
    state->treeWords = size >> 1;
    state->stream = stream;
    state->inclusiveLimit = limit;
    state->mask = 1;
    state->bitIndex = 0;
    state->byteIndex = 0;
    return 0;
}
