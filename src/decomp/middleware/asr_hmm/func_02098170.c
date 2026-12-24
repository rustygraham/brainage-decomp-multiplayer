typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    Byte unknown[0x1c];
    int count;
    const Word *offsets;
    Word unknown24;
    const Byte *data;
} Dictionary;

typedef struct {
    Dictionary *dictionary;
    Word unknown04, useTable;
    Byte encodeState[0x9c];
    Byte decodeState[0x1c];
} TextLookup;

extern void Asri_HuffEncodeReset(void *);
extern Word Asri_G2pToLowerChar(Half);
extern int Asri_HuffEncodeSymbol(void *, Word);
extern Word Asri_U16StrLen(const Half *);
extern void Asri_HuffEncodeFinish(void *, const Byte **, Word *);
extern const Word *Asri_G2pDictBinarySearch(const Byte *, int, const Word *, int, const Byte *);
extern int Asri_G2pDecodeDictEntry(void *, Word, void *, const Byte *, Word);
extern int Asri_G2pConvertByRules(Dictionary *, const Half *, Word, int, void *, Word *, Word *, Word *);
extern int Asri_G2pNormalizeScores(void *, Word *, TextLookup *);
extern Word Asri_G2pPruneCandidates(void *, Word *, Word, Word);
extern Word Asri_U16ListByteSize(const Half *);

int Asri_G2pLookupWord(TextLookup *lookup, const Half *text, Word capacity, void *buffer, Word *found, Word *size)
{
    const Word *record = 0;
    Word encodedSize = 0;
    Dictionary *dictionary = lookup->dictionary;
    Word lengths[4];
    int result, status;
    Word i;

    if (lookup->useTable) {
        status = 0;
        Asri_HuffEncodeReset(lookup->encodeState);
        for (i = 0; status >= 0 && i < Asri_U16StrLen(text) + 1; ++i)
            status = Asri_HuffEncodeSymbol(lookup->encodeState, (Half)Asri_G2pToLowerChar(text[i]));
        if (status >= 0) {
            const Byte *encoded;
            Word bits;
            Asri_HuffEncodeFinish(lookup->encodeState, &encoded, &bits);
            encodedSize = (bits + 7) >> 3;
            record = Asri_G2pDictBinarySearch(encoded, encodedSize, dictionary->offsets, dictionary->count, dictionary->data);
        }
    }
    if (record) {
        Word position = dictionary->offsets[((int)((const Byte *)record - (const Byte *)dictionary->offsets)) / 4];
        result = Asri_G2pDecodeDictEntry(buffer, *size, lookup->decodeState, dictionary->data, encodedSize + position);
        if (result)
            for (i = 0; i < capacity; ++i)
                lengths[i] = 0x377;
    } else {
        result = Asri_G2pConvertByRules(dictionary, text, 4, -206, buffer, lengths, found, size);
        if (result)
            result = Asri_G2pNormalizeScores(buffer, lengths, lookup);
    }
    if (result) {
        *found = Asri_G2pPruneCandidates(buffer, lengths, 0x250, capacity);
        *size = Asri_U16ListByteSize(buffer);
    }
    return result;
}
