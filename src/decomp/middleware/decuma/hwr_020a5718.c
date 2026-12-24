typedef unsigned char u8;

typedef struct {
    const void *nodes[4];
    u8 pad10[0x16];
    u8 count26;
} Recog020a5718;

extern int DecumaWord_NodeGetTotalScore(const void *n);

int DecumaWord_GetTopChildIndices(const Recog020a5718 *obj, int maxOut, int *outIdx) {
    int scores[4];
    int bestVal;
    int i, k;
    int bestIdx = -1;

    if (obj->count26 < maxOut) {
        maxOut = obj->count26;
    }

    for (i = 0; i < obj->count26; i++) {
        if (obj->nodes[i] != 0) {
            scores[i] = DecumaWord_NodeGetTotalScore(obj->nodes[i]);
        } else {
            scores[i] = 0x7fffffff;
        }
    }

    for (k = 0; k < maxOut; k++) {
        bestVal = 0x7fffffff;
        for (i = 0; i < obj->count26; i++) {
            if (scores[i] < bestVal) {
                bestVal = scores[i];
                bestIdx = i;
            }
        }
        scores[bestIdx] = 0x7fffffff;
        *outIdx++ = bestIdx;
    }

    return maxOut;
}
