#ifndef RECOGNITION_LEXICON_H
#define RECOGNITION_LEXICON_H

typedef struct {
    unsigned char length;
    unsigned char reserved[3];
    int offset;
} LexiconRow;

typedef struct {
    int value;
    int reserved[2];
} LexiconFrame;

typedef struct {
    int size;
    int reserved;
    const LexiconRow *rows;
    const char **words;
    const LexiconFrame *frames;
} Lexicon;

typedef struct Node Node;

typedef struct {
    const Node *const *tables;
    const unsigned char *map;
    const int *offsets;
    int silence;
    int defaultId;
    int firstPart;
    int secondPart;
    int maxLength;
    int count;
} LoadedLexicon;

typedef struct RecognitionCursor {
    struct RecognitionCursor *next;
    int *frames;
    int id;
    const unsigned char *tokens;
    short tokenIndex;
    unsigned short frameCount;
    short frameIndex;
    short value;
    unsigned short tokenCount;
} RecognitionCursor;

int Asri_TriphoneGetPhonemeCount(const LoadedLexicon *);
int Asri_TriphoneGetStateCount(const LoadedLexicon *);
int Asri_TriphoneGetMaxStates(const LoadedLexicon *);
int Asri_TriphoneGetSilenceStates(const LoadedLexicon *, const LexiconRow *, int *);
int Asri_TriphoneResolveStates(const LoadedLexicon *, const LexiconRow *, const unsigned char *, int *);
int Asri_TriphoneEvalDecisionTree(const LoadedLexicon *, const unsigned char *, int, const Node *);
int Asri_TriphoneFindInClass(unsigned int, const unsigned char *, int);

#endif
