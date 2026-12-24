#include "recognition_lexicon.h"

int Asri_CursorNextState(RecognitionCursor *cursor, const Lexicon *lexicon, const LoadedLexicon *loaded)
{
    if (cursor->frameIndex < cursor->frameCount - 1) {
        ++cursor->frameIndex;
        return cursor->frames[cursor->frameIndex];
    }
    if (cursor->tokenIndex < cursor->tokenCount - 1) {
        ++cursor->tokenIndex;
        if (loaded) {
            if (cursor->tokenIndex == 0 || cursor->tokenIndex == cursor->tokenCount - 1)
                cursor->frameCount = Asri_TriphoneGetSilenceStates(loaded, lexicon->rows, cursor->frames);
            else
                cursor->frameCount = Asri_TriphoneResolveStates(loaded, lexicon->rows, cursor->tokens + cursor->tokenIndex - 1, cursor->frames);
        } else {
            int token = cursor->tokens[cursor->tokenIndex];
            int i;
            for (i = 0; i < lexicon->rows[token].length - 2; ++i)
                cursor->frames[i] = lexicon->frames[lexicon->rows[token].offset + i + 1].value;
            cursor->frameCount = i;
        }
        cursor->frameIndex = 0;
        return cursor->frames[0];
    }
    return -1;
}
