#include "recognition_lexicon.h"
#include "portable_types.h"

int Asri_TriphoneResolveStates(const LoadedLexicon *lexicon, const LexiconRow *rows, const unsigned char *source, int *target)
{
    int count;
    int i;
    unsigned int end;
    unsigned char key[3];
    unsigned int id = source[1];
    if ((int)id > lexicon->count)
        return -1;

    count = rows[id].length - 2;
    i = 3;
    end = (unsigned int)(uptr)(key + 2);
    --i;
    do {
        *(unsigned char *)(uptr)end = lexicon->map[source[i]];
        --end;
    } while (i--);
    if (key[1] == 0xff || key[1] == lexicon->defaultId) {
        i = count - 1;
        if (count) {
            do {
                target[i] = lexicon->firstPart + (lexicon->offsets[id] + i);
            } while (i--);
        }
        return count;
    }
    i = count - 1;
    if (count) {
        do {
            target[i] = Asri_TriphoneEvalDecisionTree(lexicon, key, i, lexicon->tables[key[1]]);
        } while (i--);
    }
    return count;
}
