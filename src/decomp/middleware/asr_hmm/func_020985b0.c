typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

extern void Asri_HuffDecodeSeekBit(void *, Word);
extern int Asri_HuffDecodeSymbol(void *, Half *);

Word Asri_G2pMeasureDictStringLen(void *decoder, const Byte *unused, Word bitOffset, Word *next)
{
    Half value;
    Word count = 0;
    *next = bitOffset;
    Asri_HuffDecodeSeekBit(decoder, bitOffset);
    *next += Asri_HuffDecodeSymbol(decoder, &value);
    while (value) {
        ++count;
        *next += Asri_HuffDecodeSymbol(decoder, &value);
    }
    return count;
}
