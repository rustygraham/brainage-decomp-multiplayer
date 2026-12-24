typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

extern Word Asri_G2pMeasureDictStringLen(void *, const Byte *, Word, Word *);

Word Asri_G2pMeasureDictEntryBytes(void *decoder, const Byte *data, Word byteOffset)
{
    Word next;
    Word bytes = 0;
    Word units = Asri_G2pMeasureDictStringLen(decoder, data, byteOffset << 3, &next);
    while (units) {
        bytes += (units + 1) * 2;
        units = Asri_G2pMeasureDictStringLen(decoder, data, next, &next);
    }
    return bytes + 2;
}
