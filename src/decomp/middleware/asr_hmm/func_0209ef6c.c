extern void Asri_MarkGraphDirty(unsigned char *);
extern void Asri_InitDecoderWork(unsigned char *);

int Asri_AttachGrammarGraph(unsigned char *work, int result)
{
    Asri_MarkGraphDirty(work);
    Asri_InitDecoderWork(work);
    *(int *)(work + 0x48a0) = result;
    *(int *)(work + 0x48b0) = result;
    *(int *)(work + 0x48a8) = 32;
    return 0;
}
