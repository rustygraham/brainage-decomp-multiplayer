extern void Asri_VadShutdownStub(unsigned char *);
extern void Asri_MarkGraphDirty(unsigned char *);
extern void Asri_RestoreBaseCodebook(unsigned char *);

void Asri_EngineShutdown(unsigned char *work)
{
    Asri_VadShutdownStub(work + 0x54);
    Asri_MarkGraphDirty(work);
    Asri_RestoreBaseCodebook(work);
}
