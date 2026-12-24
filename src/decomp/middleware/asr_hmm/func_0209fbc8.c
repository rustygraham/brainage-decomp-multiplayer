extern void Asri_ScoreCodebookPart1(const short *, void *);
extern void Asri_ScoreCodebookPart2(const short *, void *);
extern void Asri_HmmViterbiStep(const short *, void *);
extern int Asri_GetBestAcousticScore(int, int, void *);
extern void Asri_AccumulateAdaptationStats(void *, const short *);

int Asri_EngineDecodeFrameStep(const short *samples, unsigned char *context)
{
    int phase = *(int *)(context + 0x693c);
    if (phase == 0) {
        Asri_ScoreCodebookPart1(samples, context + 0x418);
        *(int *)(context + 0x693c) = 1;
        return 0;
    }
    if (phase != 1)
        return -1;

    Asri_ScoreCodebookPart2(samples, context + 0x418);
    Asri_HmmViterbiStep(samples, context + 0x48a4);
    *(int *)(context + 0x414) += Asri_GetBestAcousticScore(0, 2, context + 0x418);
    Asri_AccumulateAdaptationStats(context, samples);
    *(int *)(context + 0x693c) = 0;
    return -2;
}
