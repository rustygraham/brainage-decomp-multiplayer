#ifndef RECOGNITION_IMPORT_H
#define RECOGNITION_IMPORT_H

#include "recognition_lexicon.h"

typedef struct ImportState {
    int maxLength;
    int count;
    int used;
    unsigned char tokenData[2000];
    RecognitionCursor entries[200];
    int frames[2000];
    char reserved3cfc[0x19fc7 - 0x3cfc];
    char text[];
} ImportState;

int Asri_CompileWordGraph(ImportState *, int, const char **, const short *, int,
                  const unsigned int *const *, const Lexicon *, const LoadedLexicon *);

#endif
