extern void Asri_ComputeCodebookDistances(void *, const short *, int, int);

void Asri_ScoreCodebookPart2(const short *samples, unsigned char *bank)
{
    int end = *(int *)(bank + 0x30);
    Asri_ComputeCodebookDistances(bank, samples, end * 7 / 10, end);
}
