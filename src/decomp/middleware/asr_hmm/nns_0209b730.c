typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed long s32;
typedef unsigned long u32;

typedef struct Node {
    struct Node *next;
    s32 score;
    u16 unk8;
    u16 unka;
    u16 wordId;
    u16 unke;
    u32 flags;
} Node;

typedef struct {
    u32 pad0;
    s32 numNodes;
    s32 unk8;
    u32 padc;
    Node *nodes;
} NodePool;

typedef struct {
    u8 pad[0x18];
    s32 maxResults;
} SearchConfig;

typedef struct {
    SearchConfig *cfg;
    u32 pad4;
    s32 threshold;
    NodePool *pool;
} VoiceSearchCtx;

void Asri_HmmExtractNBest(s16 *outIds, s32 *outScores, s32 *outCount, VoiceSearchCtx *ctx) {
    Node *bestNode;
    s32 bestScore;
    s32 i;
    s32 j;
    s32 nFound = 0;
    Node *p;

    do {
        NodePool *pool = ctx->pool;
        s32 numNodes = pool->numNodes;
        Node *nodes = pool->nodes;

        bestScore = -100000000;
        bestNode = &nodes[numNodes];
        i = -numNodes;
        if (i != 0) {
            p = bestNode + i;
            do {
                if (p->wordId != 0xffff && bestScore < p->score) {
                    for (j = 0; j < nFound; j++) {
                        if ((s16)p->wordId == outIds[j]) {
                            break;
                        }
                    }
                    if (j >= nFound) {
                        bestNode = p;
                        bestScore = p->score;
                    }
                }
                p++;
                i++;
            } while (i != 0);
        }

        if (bestScore != -100000000) {
            outIds[nFound] = (s16)bestNode->wordId;
            if (outScores != 0) {
                outScores[nFound] = bestScore;
            }
            nFound++;
        }
    } while (nFound < ctx->cfg->maxResults && bestScore != -100000000);

    if (nFound == 0 && bestScore == -100000000) {
        if (outIds != 0) {
            *outIds = -1;
        }
        if (outScores != 0) {
            *outScores = -100000000;
        }
        *outCount = 1;
        return;
    }
    *outCount = nFound;
}
