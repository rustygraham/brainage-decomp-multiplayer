typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    int score;
    Word entry;
    Half index, source;
} ScoredEntry;

extern void *Asri_MemMove(void *, const void *, Word);

void Asri_G2pInsertScoredCand(int capacity, ScoredEntry *entries, int *count, int score,
                  Word source, Word entry, Word index)
{
    int size = *count;
    int end = size - 1;
    int start = 0;
    if (size > 0 && score <= entries[0].score) {
        if (score <= entries[end].score) {
            start = size;
        } else if (end > 0) {
            do {
                int middle = (start + end) / 2;
                if (score > entries[middle].score)
                    end = middle;
                else
                    start = middle + 1;
            } while (start < end);
        }
    }
    if (start >= capacity)
        return;
    if (size >= capacity)
        size = capacity - 1;
    if (start < size)
        Asri_MemMove(entries + start + 1, entries + start, (size - start) * sizeof(*entries));
    entries[start].score = score;
    entries[start].source = source;
    entries[start].entry = entry;
    entries[start].index = index;
    if (*count < capacity)
        ++*count;
}
