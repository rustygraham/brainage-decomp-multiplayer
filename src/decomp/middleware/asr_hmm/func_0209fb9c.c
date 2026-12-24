extern int Asri_EngineDecodeFrameStep(const short *, void *);

void Asri_EngineDecodeFrameFull(const short *samples, void *context)
{
    while (Asri_EngineDecodeFrameStep(samples, context) != -2)
        ;
}
