#include "recognition_import.h"

extern int Asri_AttachGrammarGraph(unsigned char *, int);

typedef struct {
    char reserved0[0x46d8];
    Lexicon lexicon;
    char reserved46ec[0x487c - 0x46ec];
    LoadedLexicon loaded;
    char reserved48a0[0x51e4 - 0x48a0];
    int mode;
    char reserved51e8[0x6934 - 0x51e8];
    int rowCount;
    char reserved6938[3];
    unsigned char assembled;
    char reserved693c[0x15794 - 0x693c];
    const unsigned int *configuration[1];
    char reserved15798[0x1728c - 0x15798];
    const unsigned int *kanaConfiguration[1];
    char reserved17290[0x17c54 - 0x17290];
    unsigned char importState[];
} RecognitionWork;

int Asri_BuildGrammarGraph(RecognitionWork *work, int reserved, const char **rows, const short *values, int count)
{
    const LoadedLexicon *loaded;
    const unsigned int *const *configuration;
    int result;
    if (work->loaded.tables)
        loaded = &work->loaded;
    else
        loaded = 0;
    if (work->mode == 1)
        configuration = work->kanaConfiguration;
    else
        configuration = work->configuration;
    /* Preserve the mode read used for the import call. */
    result = Asri_CompileWordGraph((ImportState *)work->importState, *(const volatile int *)&work->mode, rows, values, count,
                           configuration, &work->lexicon, loaded);
    if (!result)
        return -1;
    Asri_AttachGrammarGraph((unsigned char *)work, result);
    work->rowCount = count;
    work->assembled = 1;
    return 0;
}

