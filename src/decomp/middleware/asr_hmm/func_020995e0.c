extern void *Asri_MemSet(void *, int, unsigned int);
extern void Asri_ComputeCodebookDistances(void *, const short *, int, int);

void Asri_ScoreCodebookPart1(const short *samples, unsigned char *bank)
{
    Asri_MemSet(bank + 0xb78, 0, *(unsigned int *)(bank + 4) * 4);
    Asri_MemSet(bank + 0x88, 0, *(unsigned int *)bank * 4);
    Asri_ComputeCodebookDistances(bank, samples, 0, *(int *)(bank + 0x30) * 7 / 10);
}
