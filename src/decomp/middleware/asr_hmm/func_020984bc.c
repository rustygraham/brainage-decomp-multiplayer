typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

extern Word Asri_G2pMeasureDictEntryBytes(void *, const Byte *, Word);
extern void Asri_HuffDecodeSeekBit(void *, Word);
extern int Asri_HuffDecodeSymbol(void *, Half *);

int Asri_G2pDecodeDictEntry(Half *out, Word available, void *decoder, const Byte *data, Word byteOffset)
{
    Word limit = available;
    int success = 1;
    void *state = decoder;
    Half *cursor = out;
    Word bytes = Asri_G2pMeasureDictEntryBytes(state, data, byteOffset);
    Word zero;
    if (bytes > limit)
        success = 0;
    else
        Asri_HuffDecodeSeekBit(state, byteOffset << 3);
    limit = 0;
    zero = limit;
    bytes >>= 1;
    for (; limit < bytes && success; ++limit) {
        success = Asri_HuffDecodeSymbol(state, cursor) >= 0 ? 1 : zero;
        ++cursor;
    }
    return success;
}
