typedef unsigned int Word;

typedef struct CandidateRecord {
    struct CandidateRecord *next;
    int score;
    unsigned short reserved8;
    unsigned short flags;
    unsigned short id;
    unsigned short reservedE;
    Word reserved10;
} CandidateRecord;

typedef struct {
    Word reserved;
    int size;
    int slotCount;
    Word reservedC;
    CandidateRecord *records;
} CandidateList;

typedef struct CandidateState {
    const void *config;
    int mode;
    int score;
    CandidateList *list;
    Word reserved10;
    int written;
    CandidateRecord *slots[(0x930 - 0x18) / sizeof(void *)];
    int count;
    int accumulatedScore;
    int support;
} CandidateState;

void Asri_HmmResetLattice(CandidateState *state)
{
    int index = -state->list->size;
    CandidateRecord *end = state->list->records - index;
    const int floor = -100000000;
    state->score = floor;
    if (state->mode != 1) {
        state->list->records[0].next = end;
        if (index++) {
            CandidateRecord *record = end + index;
            do {
                record->score = floor;
                ++record;
            } while (index++);
        }
    }
    for (index = 1; index < state->list->slotCount + 1; ++index)
        state->slots[index] = end;
    state->slots[0] = state->list->records;
    state->written = 1;
    state->list->records[0].score = 0;
    state->list->records[0].flags = 0;
    state->count = 0;
    state->accumulatedScore = 0;
    state->support = 0;
}

