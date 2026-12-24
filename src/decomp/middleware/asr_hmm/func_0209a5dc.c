typedef struct {
    unsigned char reserved0[0x670];
    int baseline;
    unsigned char reserved674[0x31f9c - 0x674];
    int written;
    int scores[10];
    int confidence[10];
    short entries[10];
    unsigned char reserved32004[0x32038 - 0x32004];
    int limit;
} RecognitionReport;

extern RecognitionReport *data_020e553c;
extern void Asri_EngineFinalizeResults(unsigned char *, short *, int *, int *, int *);
extern void Asri_ResetUtteranceState(void);
extern int _s32_div_f(int, int);

void Asri_FinalizeUtterance(void)
{
    RecognitionReport *work = data_020e553c;
    int i;
    Asri_EngineFinalizeResults((unsigned char *)work + 0x25c, work->entries, work->scores,
                  &work->written, work->confidence);
    for (i = 0; i < data_020e553c->written; ++i) {
        int base = data_020e553c->baseline;
        int divisor = base ? (base > 0 ? base : -base) : 1;
        RecognitionReport *current = data_020e553c;
        current->scores[i] = _s32_div_f((current->scores[i] - base) * 1000, divisor) + 600;
    }
    if (data_020e553c->written > data_020e553c->limit)
        data_020e553c->written = data_020e553c->limit;
    Asri_ResetUtteranceState();
}
