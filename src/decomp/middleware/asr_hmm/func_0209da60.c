#include "recognition_lexicon.h"

int Asri_TriphoneGetMaxStates(const LoadedLexicon *lexicon)
{
    return lexicon->maxLength;
}

int Asri_TriphoneGetStateCount(const LoadedLexicon *lexicon)
{
    return lexicon->firstPart + lexicon->secondPart;
}

int Asri_TriphoneGetPhonemeCount(const LoadedLexicon *lexicon)
{
    return lexicon->count;
}
