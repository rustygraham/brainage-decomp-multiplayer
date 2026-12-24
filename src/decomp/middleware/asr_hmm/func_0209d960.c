#include "recognition_import.h"

extern void *Asri_MemCpy(void *, const void *, unsigned int);

int Asri_GraphAddPronunciation(ImportState *state, const unsigned char *tokens, int length, short value)
{
    RecognitionCursor *entry = &state->entries[state->count];
    if (state->used + length > 2000)
        return -1;
    if (state->count == 200)
        return -1;
    Asri_MemCpy(state->tokenData + state->used, tokens, length);
    entry->tokens = state->tokenData + state->used;
    entry->id = state->count;
    entry->value = value;
    entry->tokenIndex = -1;
    entry->frameIndex = -1;
    if ((state->count + 1) * state->maxLength > 2000)
        return -1;

    entry->frames = state->frames + state->count * state->maxLength;
    entry->frameCount = 0;
    entry->next = entry + 1;
    entry->tokenCount = length;
    state->used += length;
    ++state->count;
    return 0;
}
