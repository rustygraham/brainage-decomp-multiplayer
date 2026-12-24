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
    int maxStates;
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
    unsigned short value;
    unsigned short tokenCount;
} RecognitionCursor;

typedef struct {
    RecognitionCursor *head;
    unsigned short value;
    unsigned short frame;
    signed char isLast;
    unsigned char flags;
} QueueEntry;

typedef struct {
    int reserved0;
    int reserved4;
    unsigned short frame;
    unsigned short reservedA;
    unsigned short value;
    unsigned short reservedE;
    unsigned int child : 15;
    unsigned int isLast : 1;
} GraphNode;

typedef struct {
    int reserved0;
    int nodeCount;
    int depth;
    int reservedC;
    GraphNode *root;
    GraphNode *nodes;
    int reserved18;
    int reserved1C;
} GraphHeader;

typedef struct {
    int maxLength;
    int count;
    int used;
    unsigned char tokenData[2000];
    RecognitionCursor entries[200];
    int frames[2000];
    GraphHeader header;
    QueueEntry queueA[200];
    QueueEntry queueB[200];
    RecognitionCursor *buckets[701];
    int activeFrames[701];
    GraphNode nodes[4000];
} ImportState;

extern int Asri_TriphoneGetStateCount(const LoadedLexicon *lexicon);
extern void *Asri_MemSet(void *output, int value, unsigned int bytes);
extern int Asri_CursorNextState(RecognitionCursor *cursor, const Lexicon *lexicon, const LoadedLexicon *loaded);
extern int Asri_CursorGetEndPhoneme(const RecognitionCursor *cursor);
extern int Asri_CursorIsAtEnd(const RecognitionCursor *cursor);

GraphHeader *Asri_BuildHmmStateGraph(ImportState *state, const Lexicon *lexicon, const LoadedLexicon *loaded)
{
    GraphHeader *header = &state->header;
    QueueEntry *curQueue;
    QueueEntry *nextQueue;
    GraphNode *outNode;
    int totalNodes;
    int hasMore;
    int curCount;
    int prevTotal;
    int childStart;
    int depth;
    int maxStates;
    int nextCount;

    if (loaded)
        maxStates = Asri_TriphoneGetStateCount(loaded);
    else
        maxStates = lexicon->maxStates;

    totalNodes = 0;
    prevTotal = 0;
    curQueue = state->queueA;
    nextQueue = state->queueB;
    outNode = state->nodes;
    curCount = 1;
    nextCount = 0;
    depth = 0;

    Asri_MemSet(header, 0, sizeof(GraphHeader));
    Asri_MemSet(curQueue, 0, state->count * sizeof(QueueEntry));
    Asri_MemSet(nextQueue, 0, state->count * sizeof(QueueEntry));
    Asri_MemSet(state->buckets, 0, (maxStates + 1) * sizeof(RecognitionCursor *));

    state->queueA[0].head = state->entries;
    curQueue[0].value = 0xffff;
    curQueue[0].isLast = 1;
    curQueue[0].frame = 0xffff;
    curQueue[0].flags = 0xff;

    ++totalNodes;
    if (totalNodes > 4000)
        return 0;
    Asri_MemSet(outNode, 0, sizeof(GraphNode));
    ++outNode;

    do {
        int j;
        int i;
        QueueEntry *tmp;

        hasMore = 0;
        childStart = 0;
        ++depth;

        for (i = 0; i < curCount; ++i) {
            int activeCount = 0;
            RecognitionCursor *cursor = curQueue[i].head;

            while (cursor) {
                RecognitionCursor *next = cursor->next;
                int frame = Asri_CursorNextState(cursor, lexicon, loaded);
                RecognitionCursor *head = state->buckets[frame + 1];
                if (head == 0) {
                    state->activeFrames[activeCount++] = frame;
                }
                state->buckets[frame + 1] = cursor;
                cursor->next = head;
                cursor = next;
            }

            for (j = 0; j < activeCount; ++j) {
                int frame = state->activeFrames[j];
                if (frame == -1) {
                    curQueue[i].value = state->buckets[0]->value;
                    if (j == activeCount - 1 && activeCount != 1) {
                        nextQueue[nextCount - 1].isLast = 1;
                    }
                } else {
                    RecognitionCursor *prev;
                    RecognitionCursor *c;
                    int splitCount;

                    hasMore = 1;
                    nextQueue[nextCount].head = state->buckets[frame + 1];
                    nextQueue[nextCount].value = 0xffff;
                    nextQueue[nextCount].isLast = (j == activeCount - 1) ? 1 : 0;
                    nextQueue[nextCount].frame = frame;
                    nextQueue[nextCount].flags = Asri_CursorGetEndPhoneme(state->buckets[frame + 1]);

                    prev = 0;
                    c = state->buckets[frame + 1];
                    splitCount = 0;
                    while (c) {
                        RecognitionCursor *next = c->next;
                        if (Asri_CursorIsAtEnd(c)) {
                            if (splitCount != 0) {
                                prev->next = 0;
                                nextQueue[nextCount].isLast = 0;
                                ++nextCount;
                                nextQueue[nextCount].head = c;
                                nextQueue[nextCount].value = 0xffff;
                                nextQueue[nextCount].frame = frame;
                                nextQueue[nextCount].flags = Asri_CursorGetEndPhoneme(state->buckets[frame + 1]);
                                nextQueue[nextCount].isLast = (j == activeCount - 1) ? 1 : 0;
                            }
                            ++splitCount;
                        }
                        prev = c;
                        c = next;
                    }
                    ++nextCount;
                }
                state->buckets[frame + 1] = 0;
            }

            ++totalNodes;
            if (totalNodes > 4000)
                return 0;
            Asri_MemSet(outNode, 0, sizeof(GraphNode));
            outNode->value = curQueue[i].value;
            if (activeCount == 1 && outNode->value != 0xffff) {
                outNode->child = 0x7fff;
            } else {
                outNode->child = childStart + (prevTotal + curCount);
            }
            outNode->isLast = curQueue[i].isLast;
            outNode->frame = curQueue[i].frame;
            childStart = nextCount;
            ++outNode;
        }

        prevTotal += curCount;
        curCount = nextCount;
        tmp = curQueue;
        curQueue = nextQueue;
        nextQueue = tmp;
        nextCount = 0;
    } while (hasMore);

    ++totalNodes;
    if (totalNodes > 4000)
        return 0;
    Asri_MemSet(outNode, 0, sizeof(GraphNode));
    outNode->value = 0xffff;
    outNode->child = 0x7fff;
    outNode->isLast = 1;
    outNode->frame = 0xffff;

    header->root = &state->nodes[1];
    header->nodes = state->nodes;
    header->nodeCount = prevTotal + curCount;
    header->depth = depth;
    return header;
}
