typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    Word reserved;
    const void *characters;
} Dictionary;

extern Word Asri_U16StrLen(const Half *);
extern int Asri_G2pToLowerChar(int);
extern int Asri_G2pIsValidChar(const void *, Word);
extern int Asri_G2pViterbiSearch(const void *, const Half *, Word, int, void *, Word *, Word *, Word *);

int Asri_G2pConvertByRules(Dictionary *dictionary, const Half *text, Word capacity, int threshold,
                  void *buffer, Word *scores, Word *found, Word *size)
{
    Half normalized[34];
    int success = 1;
    int input, output, zero, length;
    length = Asri_U16StrLen(text);
    ++length;
    output = 0;
    input = output;
    zero = output;
    for (; success && input < length; ++input) {
        normalized[output] = Asri_G2pToLowerChar(text[input]);
        if (Asri_G2pIsValidChar(dictionary->characters, normalized[output]))
            ++output;
        else if (normalized[output] != 0x2d && normalized[output] != 0)
            success = zero;
    }
    if (success)
        success = Asri_G2pViterbiSearch(dictionary->characters, normalized, capacity, threshold, buffer, scores, found, size);
    return success;
}
