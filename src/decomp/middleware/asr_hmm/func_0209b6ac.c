typedef unsigned int Word;

typedef struct {
    Word reserved[0x930 / sizeof(Word)];
    int count;
    int score;
    int support;
} QualificationState;

extern int _s32_div_f(int, int);
extern void Asri_HmmExtractNBest(short *, int *, int *, QualificationState *);

void Asri_HmmFinishDecode(short *entries, int *scores, int *written, QualificationState *state)
{
    if (state->count) {
        state->score = _s32_div_f(state->score, state->count);
        state->support = _s32_div_f(state->support * 100, state->count);
    }
    if (state->count < 3) {
        *written = 0;
        return;
    }
    Asri_HmmExtractNBest(entries, scores, written, state);
}
