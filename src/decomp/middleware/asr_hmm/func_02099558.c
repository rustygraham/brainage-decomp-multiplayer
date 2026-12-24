typedef struct {
    int length;
    unsigned int unknown[33];
    int scores[1];
} ScoreList;

int Asri_GetBestAcousticScore(const void *unused0, const void *unused1, const ScoreList *list)
{
    int length = list->length;
    int i = length - 1;
    const int *score = list->scores + i;
    int best = -100000000;
    if (length) {
        do {
            int value = *score;
            if (value && value >= best)
                best = value;
            --score;
        } while (i--);
    }
    return best;
}
