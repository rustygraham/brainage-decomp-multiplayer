#include "recognition_lexicon.h"

int Asri_CursorIsAtEnd(const RecognitionCursor *cursor)
{
    if (cursor->frameIndex == cursor->frameCount - 1 && cursor->tokenIndex == cursor->tokenCount - 1)
        return 1;
    return 0;
}
