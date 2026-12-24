#include "recognition_import.h"

typedef struct {
    const unsigned int *const *configuration;
    int mode;
    unsigned int format;
    const char **words;
    int wordCount;
    int flag;
    int silence;
    short value;
} ImportOptions;

extern int Asri_JpInitTables(void);
extern unsigned int Asri_G2pGetFormatId(const unsigned int *const *);
extern int Asri_StrCmp(const char *, const char *);
extern char *Asri_StrCpy(char *, const char *);
extern int Asri_CompilePhrasePronunciations(ImportState *, ImportOptions *, char *);
extern int Asri_BuildHmmStateGraph(ImportState *, const Lexicon *, const LoadedLexicon *);
extern const char data_020d2ac8[];

int Asri_CompileWordGraph(ImportState *state, int mode, const char **rows, const short *values, int rowCount,
                  const unsigned int *const *configuration, const Lexicon *lexicon, const LoadedLexicon *loaded)
{
    ImportOptions options;
    int result = 0;
    int index;
    if (loaded && lexicon->size != Asri_TriphoneGetPhonemeCount(loaded))
        return 0;
    state->count = 0;
    state->used = 0;
    if (loaded) {
        state->maxLength = Asri_TriphoneGetMaxStates(loaded);
    } else {
        int size, i;
        state->maxLength = 0;
        size = lexicon->size;
        i = size - 1;
        if (size) {
            do {
                int length = lexicon->rows[i].length;
                if (length <= state->maxLength)
                    length = state->maxLength;
                state->maxLength = length;
            } while (i--);
        }
        state->maxLength -= 2;
    }
    options.flag = 2;
    options.configuration = configuration;
    options.mode = mode;
    if (mode == 1) {
        if (!Asri_JpInitTables())
            return 0;
        options.format = 0;
    } else {
        options.format = Asri_G2pGetFormatId(configuration);
    }
    if (loaded) {
        options.silence = loaded->silence;
        if (options.silence > lexicon->size)
            return 0;
        options.words = 0;
    } else {
        int size = lexicon->size;
        int i = size - 1;
        if (size) {
            do {
                if (Asri_StrCmp(lexicon->words[i], data_020d2ac8) == 0) {
                    options.silence = i;
                    break;
                }
            } while (i--);
        }
        if (i == -1)
            return 0;
        options.words = lexicon->words;
        options.wordCount = lexicon->size;
    }
    for (index = 0; index < rowCount; ++index) {
        Asri_StrCpy(state->text, rows[index]);
        options.value = values[index];
        if (options.mode == 6) {
            char *cursor = state->text;
            char letter = *cursor;
            while (letter) {
                if (letter == -33) {
                    char *end;
                    *cursor = 's';
                    end = cursor + 1;
                    while (*end)
                        ++end;
                    end[1] = 0;
                    while (end > cursor) {
                        *end = end[-1];
                        --end;
                    }
                    cursor += 2;
                } else {
                    ++cursor;
                }
                letter = *cursor;
            }
        }
        if (Asri_CompilePhrasePronunciations(state, &options, state->text))
            return 0;
    }
    if (state->count) {
        state->entries[state->count - 1].next = 0;
        result = Asri_BuildHmmStateGraph(state, lexicon, loaded);
    }
    return result;
}

