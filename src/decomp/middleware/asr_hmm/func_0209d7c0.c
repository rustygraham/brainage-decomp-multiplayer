#include "recognition_lexicon.h"

int Asri_CursorGetEndPhoneme(const RecognitionCursor *cursor)
{
    if (cursor->frameIndex == cursor->frameCount - 1)
        return cursor->tokens[cursor->tokenIndex];
    return 0xff;
}
