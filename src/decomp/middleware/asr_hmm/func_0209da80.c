#include "recognition_lexicon.h"

int Asri_TriphoneGetSilenceStates(const LoadedLexicon *lexicon, const LexiconRow *rows, int *target)
{
    int index;
    int count = rows[lexicon->silence].length - 2;
    index = count - 1;
    if (count) {
        do {
            target[index] = lexicon->firstPart + (lexicon->offsets[lexicon->silence] + index);
        } while (index--);
    }
    return count;
}
